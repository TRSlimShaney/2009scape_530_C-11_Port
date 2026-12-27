#include "ui/MouseRecorder.h"

#include "client/Client.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <climits>
#include <mutex>
#include <thread>
#include <vector>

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

std::mutex s_lock;  // for s_places
std::vector<Place> s_places;
std::atomic<bool> s_isRunning(false);

Place s_last = {0, 0};  // that was sent
int s_idle = 0;         // places since then that were the same

void record() {
    while (s_isRunning) {
        {
            std::lock_guard<std::mutex> lock(s_lock);
            if (s_places.size() < MAX_PLACES) s_places.push_back({theClient().mouse.lastMouseX, theClient().mouse.lastMouseY});
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

// A place is sent as the way from the last, if that is short, with the time since then.
void send(Packet& out, const Place& place) {
    const bool isOutside = place.x == -1 && place.y == -1;
    const int x = isOutside ? -1 : std::max(0, std::min(place.x, 65534)), y = isOutside ? -1 : std::max(0, std::min(place.y, 65534));
    const int dx = x - s_last.x, dy = y - s_last.y;
    if (dx == 0 && dy == 0) {
        if (s_idle < 2047) s_idle++;
        return;
    }
    s_last = {x, y};
    const auto isWithin = [=](int limit) { return dx >= -limit && dx < limit && dy >= -limit && dy < limit; };
    if (s_idle < 8 && isWithin(32)) {
        out.p2((s_idle << 12) + ((dx + 32) << 6) + dy + 32);
    } else if (s_idle < 32 && isWithin(128)) {
        out.p1(s_idle + 128);
        out.p2(((dx + 128) << 8) + dy + 128);
    } else {
        if (s_idle < 32) out.p1(s_idle + 192);
        else out.p2(s_idle + 57344);
        out.p4(isOutside ? INT_MIN : x | y << 16);
    }
    s_idle = 0;
}

} // namespace

void MouseRecorder::start() {
    if (!s_isRunning.exchange(true)) std::thread(record).detach();
}

void MouseRecorder::stop() { s_isRunning = false; }

void MouseRecorder::reset() {
    std::lock_guard<std::mutex> lock(s_lock);
    s_places.clear();
    s_idle = 0;
}

void MouseRecorder::send(Packet& out) {
    std::lock_guard<std::mutex> lock(s_lock);
    if (!isWanted) s_places.clear();
    if (!isWanted || (theClient().mouse.clickButton == 0 && s_places.size() < PLACES_TO_SEND)) return;
    out.p1isaac(ClientProt::EVENT_MOUSE_MOVE);
    out.p1(0);
    const int start = out.offset;
    size_t sent = 0;
    while (sent < s_places.size() && out.offset - start < MAX_LENGTH) rt4::send(out, s_places[sent++]);
    out.psize1(out.offset - start);
    s_places.erase(s_places.begin(), s_places.begin() + sent);
}

} // namespace rt4
