// The download queue (Js5NetQueue) against a server held in memory: what it asks for, how it puts
// the 512-byte blocks of an answer together, and what it does when the connection goes wrong.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "core/Array.h"
#include "core/Errors.h"
#include "core/QuickExit.h"
#include "platform/Net.h"
#include "cache/Js5NetQueue.h"
#include "cache/Js5NetRequest.h"
#include "core/Buffer.h"
#include "net/Connection.h"

using namespace rt4;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

typedef std::vector<int> Bytes;

struct Server {
    Bytes data;
    size_t pos = 0;
    Bytes received;
    void send(const Bytes& b) { data.insert(data.end(), b.begin(), b.end()); }
};

struct ServerSocket : public platform::Socket {
    explicit ServerSocket(const std::shared_ptr<Server>& server) : server(server) {}
    int available() override { return (int)(server->data.size() - server->pos); }
    int receive(int8_t* to, int length) override {
        const int n = std::min(length, available());
        for (int i = 0; i < n; i++) to[i] = (int8_t)server->data[server->pos++];
        return n;
    }
    void send(const int8_t* from, int length) override {
        for (int i = 0; i < length; i++) server->received.push_back(from[i] & 0xFF);
    }
    bool sendsAtOnce() const override { return true; }
    const std::shared_ptr<Server> server;
};

struct Link {
    std::shared_ptr<Server> server = std::make_shared<Server>();
    Owned<Connection> socket = makeOwned<Connection>(std::unique_ptr<platform::Socket>(new ServerSocket(server)));
    // what the client has written since the last call
    Bytes sent() {
        Bytes out;
        out.swap(server->received);
        return out;
    }
};

// A group's answer as the server sends it: its place, then the packed data in blocks of 512 with a
// 0xFF at the start of each but the first.
Bytes answer(int archive, int group, bool prefetch, int type, int length) {
    Bytes b = {archive, group >> 8, group & 0xFF, type | (prefetch ? 0x80 : 0), length >> 24 & 0xFF, length >> 16 & 0xFF, length >> 8 & 0xFF, length & 0xFF};
    int body = length + (type == 0 ? 0 : 4);
    for (int i = 0; i < body; i++) {
        if (b.size() % 512 == 0) b.push_back(0xFF);
        b.push_back((i * 7 + 3) & 0xFF);
    }
    return b;
}

bool holds(const Ref<Js5NetRequest>& r, int type, int length) {
    if (r->incomplete) return false;
    Array<int8_t> d = r->getData();
    int body = length + (type == 0 ? 0 : 4);
    if (d.length() != 5 + body + r->trailerLength || d[0] != (int8_t)type) return false;
    if (((d[1] & 0xFF) << 24 | (d[2] & 0xFF) << 16 | (d[3] & 0xFF) << 8 | (d[4] & 0xFF)) != length) return false;
    for (int i = 0; i < body; i++) {
        if ((d[5 + i] & 0xFF) != ((i * 7 + 3) & 0xFF)) return false;
    }
    return true;
}

void requests() {
    Owned<Js5NetQueue> queue = makeOwned<Js5NetQueue>();
    expect(queue->loop(), "with no connection and nothing asked for, all is well");
    Ref<Js5NetRequest> urgent = queue->read(8, 2, 0x1234, true);
    expect(!queue->loop(), "with no connection, a request waits");
    Link c;
    queue->start(false, std::move(c.socket));
    expect(c.sent() == Bytes({6, 0, 0, 3, 3, 0, 0, 0}), "a new connection starts with a greeting and 'logged out'");
    Ref<Js5NetRequest> prefetch = queue->read(2, 0, 5, false);
    expect(queue->getUrgentRequestCount() == 1 && queue->getPrefetchRequestCount() == 1, "both requests are counted");
    expect(queue->loop(), "the connection holds");
    expect(c.sent() == Bytes({1, 8, 0x12, 0x34, 0, 2, 0, 5}), "urgent requests are asked for first");
    expect(queue->loop() && c.sent().empty(), "nothing is asked for twice");
    // 5,000 bytes in pieces of 300, so that headers, block marks and data are cut anywhere
    Bytes all = answer(8, 0x1234, false, 2, 5000);
    Bytes second = answer(2, 5, true, 0, 700);
    all.insert(all.end(), second.begin(), second.end());
    bool grew = true;
    int percent = 0;
    for (size_t at = 0; at < all.size(); at += 300) {
        c.server->send(Bytes(all.begin() + at, all.begin() + std::min(at + 300, all.size())));
        grew = grew && queue->loop();
        if (urgent->incomplete) {
            int now = urgent->getPercentageComplete();
            grew = grew && now >= percent && now <= 100;
            percent = now;
        }
    }
    expect(grew && percent > 80, "the progress of a download only grows");
    expect(holds(urgent, 2, 5000), "a packed answer over several blocks comes together");
    expect(holds(prefetch, 0, 700), "and an unpacked one after it, marked as fetched ahead");
    expect(queue->getUrgentRequestCount() == 0 && queue->getPrefetchRequestCount() == 0, "nothing is left to come");
    queue->writeLoggedIn(true);
    queue->drop();
    expect(c.sent() == Bytes({2, 0, 0, 0, 7, 0, 0, 0}), "'logged in' and 'drop everything' are sent");
}

void encrypted() {
    Owned<Js5NetQueue> queue = makeOwned<Js5NetQueue>();
    Link first;
    queue->start(true, std::move(first.socket));
    queue->rekey();
    expect(!queue->isConnected() && queue->response == -1 && queue->errors == 1, "a bad checksum closes the connection");
    int key = queue->encryptionKey();
    expect(key != 0, "and chooses a key to scramble the next one with");
    Ref<Js5NetRequest> r = queue->read(1, 0, 9, true);
    Link c;
    queue->start(true, std::move(c.socket));
    expect(c.sent() == Bytes({6, 0, 0, 3, 2, 0, 0, 0, 4, key, 0, 0}), "the server is told the key");
    queue->loop();
    Bytes b = answer(1, 9, false, 0, 1200);
    for (int& v : b) v ^= key;
    c.server->send(b);
    queue->loop();
    expect(holds(r, 0, 1200), "a scrambled answer is read");
}

void troubles() {
    Owned<Js5NetQueue> queue = makeOwned<Js5NetQueue>();
    Ref<Js5NetRequest> r = queue->read(3, 0, 1, true);
    Ref<Js5NetRequest> p = queue->read(3, 0, 2, false);
    Link c;
    queue->start(false, std::move(c.socket));
    queue->loop();
    c.server->send(answer(3, 77, false, 0, 10));
    expect(!queue->loop() && !queue->isConnected() && queue->response == -2 && queue->errors == 1, "an answer nobody asked for closes the connection");
    Link again;
    queue->start(false, std::move(again.socket));
    again.sent();
    queue->loop();
    expect(again.sent() == Bytes({1, 3, 0, 1, 0, 3, 0, 2}), "what had not come is asked for again on the next one");
    Bytes b = answer(3, 1, false, 0, 600);
    b[512] = 0x55;  // where the second block's mark belongs
    again.server->send(b);
    queue->loop();
    expect(r->incomplete, "a block without its mark ends the download");
    Link third;
    queue->start(false, std::move(third.socket));
    queue->loop();
    b = answer(3, 1, false, 0, 600);
    b.resize(512);
    Bytes other = answer(3, 2, true, 0, 700);
    b.insert(b.end(), other.begin(), other.end());
    third.server->send(b);
    queue->loop();
    expect(r->incomplete && holds(p, 0, 700), "an answer may be broken off for another one between two blocks");
    for (int i = queue->getUrgentRequestCount(); i < 20; i++) queue->read(4, 0, i, true);
    expect(queue->isUrgentRequestQueueFull() && !queue->isPrefetchRequestQueueFull(), "twenty requests are the most");
    bool refused = false;
    try {
        queue->read(4, 0, 99, true);
    } catch (const Error&) {
        refused = true;
    }
    expect(refused, "one more is refused");
    queue->quit();
}

} // namespace

int main() {
    requests();
    encrypted();
    troubles();
    std::printf(failures ? "%d FAILED\n" : "PASS\n", failures);
    std::fflush(stdout);
    quickExit(failures ? 1 : 0);
}
