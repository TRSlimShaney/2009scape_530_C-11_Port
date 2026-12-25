// The download queue (Js5NetQueue) against a server held in memory: what it asks for, how it puts
// the 512-byte blocks of an answer together, and what it does when the connection goes wrong.
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "jvm/QuickExit.h"
#include "platform/jext.h"
#include "cache/Js5NetQueue.h"
#include "cache/Js5NetRequest.h"
#include "core/Buffer.h"
#include "net/BufferedSocket.h"
#include "net/PrivilegedRequest.h"
#include "net/SignLink.h"

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;
using namespace rt4;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

typedef std::vector<int> Bytes;

struct ServerStream : public jext::java_io_InputStream {
    Bytes data;
    size_t pos = 0;
    void send(const Bytes& b) { data.insert(data.end(), b.begin(), b.end()); }
    int read() override { return pos < data.size() ? data[pos++] & 0xFF : -1; }
    int read(const JArray<int8_t>& b, int off, int len) override {
        if (pos >= data.size()) return -1;
        int n = (int)std::min((size_t)len, data.size() - pos);
        for (int i = 0; i < n; i++) b[off + i] = (int8_t)data[pos + i];
        pos += n;
        return n;
    }
    int available() override { return (int)(data.size() - pos); }
};

struct NullOutput : public jext::java_io_OutputStream {
    void write(int) override {}
};

struct Connection {
    Ref<ServerStream> server = jnew<ServerStream>();
    Ref<BufferedSocket> socket;
    Connection() {
        socket = jnew<BufferedSocket>(jext::java_net_Socket::fromStreams(server, jnew<NullOutput>()), Ref<SignLink>());
        // a writer thread that never runs, so what is written stays in the socket's buffer
        Ref<PrivilegedRequest> writer = jnew<PrivilegedRequest>();
        writer->status = 2;
        socket->thread = writer;
    }
    // what the client has written since the last call
    Bytes sent() {
        Bytes out;
        if (!socket->buffer) return out;
        for (; socket->readPointer != socket->writePointer; socket->readPointer = (socket->readPointer + 1) % socket->buffer.length())
            out.push_back(socket->buffer[socket->readPointer] & 0xFF);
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
    JArray<int8_t> d = r->getData();
    int body = length + (type == 0 ? 0 : 4);
    if (d.length() != 5 + body + r->trailerLength || d[0] != (int8_t)type) return false;
    if (((d[1] & 0xFF) << 24 | (d[2] & 0xFF) << 16 | (d[3] & 0xFF) << 8 | (d[4] & 0xFF)) != length) return false;
    for (int i = 0; i < body; i++) {
        if ((d[5 + i] & 0xFF) != ((i * 7 + 3) & 0xFF)) return false;
    }
    return true;
}

void requests() {
    Ref<Js5NetQueue> queue = jnew<Js5NetQueue>();
    expect(queue->loop(), "with no connection and nothing asked for, all is well");
    Ref<Js5NetRequest> urgent = queue->read(8, 2, 0x1234, true);
    expect(!queue->loop(), "with no connection, a request waits");
    Connection c;
    queue->start(false, c.socket);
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
    Ref<Js5NetQueue> queue = jnew<Js5NetQueue>();
    Connection first;
    queue->start(true, first.socket);
    queue->rekey();
    expect(!queue->isConnected() && queue->response == -1 && queue->errors == 1, "a bad checksum closes the connection");
    int key = queue->encryptionKey();
    expect(key != 0, "and chooses a key to scramble the next one with");
    Ref<Js5NetRequest> r = queue->read(1, 0, 9, true);
    Connection c;
    queue->start(true, c.socket);
    expect(c.sent() == Bytes({6, 0, 0, 3, 2, 0, 0, 0, 4, key, 0, 0}), "the server is told the key");
    queue->loop();
    Bytes b = answer(1, 9, false, 0, 1200);
    for (int& v : b) v ^= key;
    c.server->send(b);
    queue->loop();
    expect(holds(r, 0, 1200), "a scrambled answer is read");
}

void troubles() {
    Ref<Js5NetQueue> queue = jnew<Js5NetQueue>();
    Ref<Js5NetRequest> r = queue->read(3, 0, 1, true);
    Ref<Js5NetRequest> p = queue->read(3, 0, 2, false);
    Connection c;
    queue->start(false, c.socket);
    queue->loop();
    c.server->send(answer(3, 77, false, 0, 10));
    expect(!queue->loop() && !queue->isConnected() && queue->response == -2 && queue->errors == 1, "an answer nobody asked for closes the connection");
    Connection again;
    queue->start(false, again.socket);
    again.sent();
    queue->loop();
    expect(again.sent() == Bytes({1, 3, 0, 1, 0, 3, 0, 2}), "what had not come is asked for again on the next one");
    Bytes b = answer(3, 1, false, 0, 600);
    b[512] = 0x55;  // where the second block's mark belongs
    again.server->send(b);
    queue->loop();
    expect(r->incomplete, "a block without its mark ends the download");
    Connection third;
    queue->start(false, third.socket);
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
    } catch (const jvm::RuntimeException&) {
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
    jvm::runBeforeQuickExit();
    std::_Exit(failures ? 1 : 0);
}
