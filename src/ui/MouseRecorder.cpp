#include "ui/MouseRecorder.h"

#include "client/Client.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <climits>
#include <mutex>
#include <thread>
#include <vector>

#include "core/MonotonicClock.h"
#include "core/OneThread.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "ui/Mouse.h"

namespace rt4 {

namespace {

struct Place {
    int x, y;  // -1, -1 when it's outside of the window
};
const size_t MAX_PLACES = 500, PLACES_TO_SEND = 40;
const int MAX_LENGTH = 240;
const int EVERY = 50;  // milliseconds

} // namespace

struct MouseRecorder::Hidden {
    std::mutex lock;  // for places
    std::vector<Place> places;
    std::atomic<bool> isRunning{false};
    std::thread thread;
    int64_t next = 0;     // with OneThread, when the next place is noted
    Place last = {0, 0};  // that was sent
    int idle = 0;         // places since then that were the same
};

namespace {

typedef MouseRecorder::Hidden Hidden;

void note(Client& client, Hidden& my) {
    std::lock_guard<std::mutex> lock(my.lock);
    if (my.places.size() < MAX_PLACES) my.places.push_back({client.mouse.lastMouseX, client.mouse.lastMouseY});
}

void record(Client& client, Hidden& my) {
    while (my.isRunning) {
        note(client, my);
        std::this_thread::sleep_for(std::chrono::milliseconds(EVERY));
    }
}

// Without a thread, from the game's steps
void noteIfDue(Client& client, Hidden& my) {
    const int64_t now = MonotonicClock::currentTimeMillis();
    if (!my.isRunning || now < my.next) return;
    note(client, my);
    my.next = std::max(my.next + EVERY, now);
}

// A place is sent as the way from the last, if that is short, with the time since then.
void send(Hidden& my, Packet& out, const Place& place) {
    const bool isOutside = place.x == -1 && place.y == -1;
    const int x = isOutside ? -1 : std::max(0, std::min(place.x, 65534)), y = isOutside ? -1 : std::max(0, std::min(place.y, 65534));
    const int dx = x - my.last.x, dy = y - my.last.y;
    if (dx == 0 && dy == 0) {
        if (my.idle < 2047) my.idle++;
        return;
    }
    my.last = {x, y};
    const auto isWithin = [=](int limit) { return dx >= -limit && dx < limit && dy >= -limit && dy < limit; };
    if (my.idle < 8 && isWithin(32)) {
        out.p2((my.idle << 12) + ((dx + 32) << 6) + dy + 32);
    } else if (my.idle < 32 && isWithin(128)) {
        out.p1(my.idle + 128);
        out.p2(((dx + 128) << 8) + dy + 128);
    } else {
        if (my.idle < 32) out.p1(my.idle + 192);
        else out.p2(my.idle + 57344);
        out.p4(isOutside ? INT_MIN : x | y << 16);
    }
    my.idle = 0;
}

} // namespace

MouseRecorder::MouseRecorder(Client& client) : client_(client), hidden(new Hidden()) {}
MouseRecorder::~MouseRecorder() {
    stop();
    if (hidden->thread.joinable()) hidden->thread.join();
}

void MouseRecorder::start() {
    Hidden& my = *hidden;
    if (my.isRunning.exchange(true) || OneThread::isOn()) return;
    if (my.thread.joinable()) my.thread.join();  // it was told to end before
    my.thread = std::thread([&my, this] { record(client_, my); });
}

void MouseRecorder::stop() { Hidden& my = *hidden; my.isRunning = false; }

void MouseRecorder::reset() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    my.places.clear();
    my.idle = 0;
}

void MouseRecorder::send(Packet& out) {
    Hidden& my = *hidden;
    if (OneThread::isOn()) noteIfDue(client_, my);
    std::lock_guard<std::mutex> lock(my.lock);
    if (!isWanted) my.places.clear();
    if (!isWanted || (client_.mouse.clickButton == 0 && my.places.size() < PLACES_TO_SEND)) return;
    out.p1isaac(ClientProt::EVENT_MOUSE_MOVE);
    out.p1(0);
    const int start = out.offset;
    size_t sent = 0;
    while (sent < my.places.size() && out.offset - start < MAX_LENGTH) rt4::send(my, out, my.places[sent++]);
    out.psize1(out.offset - start);
    my.places.erase(my.places.begin(), my.places.begin() + sent);
}

} // namespace rt4
