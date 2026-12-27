// See PadQueue.h.
#include "gamepad/PadQueue.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#include "core/Object.h"
#include "platform/Gamepad.h"
#include "core/Text.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadTargets.h"
#include "ui/OpenInterfaces.h"
#include "ui/InterfaceList.h"
#include "ui/Selection.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {

constexpr int PadQueue::MOST;

namespace {

// Seconds of doing nothing: two of the server's steps, and one more before it has begun.
const double FINISHED = 1.2, NEVER_BEGAN = 1.8;
const double NOTE_TIME = 2.5;

bool acting(Client& client) { return client.players.self->stepCount > 0 || client.players.self->action.id != -1; }

// Between two blows the player only faces the other.
bool fighting(Client& client) {
    const int who = client.players.self->faceEntity;
    if (who == -1) return false;
    if (who < 32768) return who < client.npcs.npcs.length() && client.npcs.npcs.at(who) != nullptr;
    return who - 32768 < client.players.players.length() && client.players.players.at(who - 32768) != nullptr;
}

// A dialogue, a bank and so on: what the client closes as one.
bool windowOpen(Client& client) {
    return client.interfaces.openInterfaces.find([](const OpenInterface& each) { return each.type == 0; }) != nullptr;
}

} // namespace

struct PadQueue::Hidden {
    std::vector<PadQueue::Entry> waiting;
    PadQueue::Entry doing;
    bool isDoing = false, now = false;  // now: without waiting for what is being done
    PadQueue::Judge judge;
    Text note;
    double noteFor = 0.0;
    int playerX = 0, playerY = 0, plane = -1;
};

namespace {

typedef PadQueue::Hidden Hidden;

void note(Hidden& my, const Text& op, const char* what) {
    my.note = op + Text(what);
    my.noteFor = NOTE_TIME;
}

bool perform(Client& client, const PadQueue::Entry& e) { return e.walk ? client.padControls.walkTowards(e.x0, e.y0) : client.padTargets.perform(e); }

} // namespace

PadQueue::PadQueue(Client& client) : client_(client), hidden(new Hidden()) {}
PadQueue::~PadQueue() = default;

bool PadQueue::Judge::done(bool busy, double seconds) {
    if (busy) {
        begun = true;
        idle = 0.0;
        return false;
    }
    idle += seconds;
    return idle >= (begun ? FINISHED : NEVER_BEGAN);
}

bool PadQueue::Entry::rebase(int toX, int toY) {
    const int dx = originX - toX, dy = originY - toY;
    if (dx == 0 && dy == 0) return true;
    x0 += dx;
    x1 += dx;
    y0 += dy;
    y1 += dy;
    originX = toX;
    originY = toY;
    if (x0 < 0 || y0 < 0 || x0 > 103 || y0 > 103) return false;
    // bits 0 to 13 of a key are its tile
    if (!walk) key = (key & ~(int64_t)0x3FFF) | (int64_t)((((int)key & 0x7F) + dx) & 0x7F) | (int64_t)((((int)key >> 7 & 0x7F) + dy) & 0x7F) << 7;
    return true;
}

bool PadQueue::on() { return client_.padSettings.now().sky && client_.padSettings.queuesActions() && client_.padControls.playing(); }

bool PadQueue::busy() { Hidden& my = *hidden; return on() && (my.isDoing || !my.waiting.empty() || acting(client_)); }

bool PadQueue::any() { Hidden& my = *hidden; return on() && !my.waiting.empty(); }

void PadQueue::begun(const Entry& e) {
    Hidden& my = *hidden;
    my.doing = e;
    my.isDoing = true;
    my.now = false;
    my.judge = Judge();
}

void PadQueue::doNow(const Entry& e) {
    Hidden& my = *hidden;
    my.waiting.assign(1, e);
    my.now = true;
}

void PadQueue::add(const Entry& e) {
    Hidden& my = *hidden;
    if ((int)my.waiting.size() < MOST) my.waiting.push_back(e);
    else note(my, e.op, ": the queue is full");
}

void PadQueue::takeBack() {
    Hidden& my = *hidden;
    if (!my.waiting.empty()) my.waiting.pop_back();
}

void PadQueue::clear() {
    Hidden& my = *hidden;
    my.waiting.clear();
    my.isDoing = my.now = false;
}

void PadQueue::frame(double seconds) {
    Hidden& my = *hidden;
    if (!on()) {
        clear();
        my.noteFor = 0.0;
        return;
    }
    my.noteFor = std::max(0.0, my.noteFor - seconds);
    // died, or taken elsewhere: what was planned here is over
    const int x = client_.camera.originX + client_.players.self->steps[0].x, y = client_.camera.originY + client_.players.self->steps[0].y;
    if (std::max(std::abs(x - my.playerX), std::abs(y - my.playerY)) > 8 || client_.user.plane != my.plane) clear();
    my.playerX = x;
    my.playerY = y;
    my.plane = client_.user.plane;
    if (my.isDoing && my.judge.done(acting(client_) || (my.doing.fight && fighting(client_)), seconds)) my.isDoing = false;
    for (size_t i = 0; i < my.waiting.size();) {
        if (my.waiting[i].rebase(client_.camera.originX, client_.camera.originY)) i++;
        else my.waiting.erase(my.waiting.begin() + (std::ptrdiff_t)i);
    }
}

void PadQueue::run() {
    Hidden& my = *hidden;
    if (!on() || my.waiting.empty()) return;
    if (!my.now && (my.isDoing || windowOpen(client_))) return;
    if (client_.selection.kind != Selection::NONE) return;  // its options would be other ones
    const Entry e = my.waiting.front();
    my.waiting.erase(my.waiting.begin());
    my.now = false;
    if (perform(client_, e)) begun(e);
    else note(my, e.op, e.walk ? ": no way there" : ": not there any more");
}

void PadQueue::draw(int left, int top) {
    Hidden& my = *hidden;
    if (!on()) return;
    const int x = left + 8, step = PadDraw::HEIGHT + 3;
    int y = top + 26;
    auto row = [&](const Text& number, const Text& op, int colour, int alpha) {
        const int indent = number != nullptr ? 14 : 0;
        PadDraw::fill(client_, x - 3, y - 1, indent + PadDraw::textWidth(client_, op) + 7, PadDraw::HEIGHT + 2, 0, alpha);
        if (number != nullptr) PadDraw::text(client_, number, x, y, 0xFFC83C);
        PadDraw::text(client_, op, x + indent, y, colour);
        y += step;
    };
    static const Text NOW = ">";
    if (my.isDoing) row(NOW, my.doing.op, 0xFFFFFF, 170);
    for (size_t i = 0; i < my.waiting.size(); i++) {
        const Text number = Text(std::to_string(i + 1));
        row(number, my.waiting[i].op, 0xC8C8C8, 110);
        client_.padTargets.markWaiting(my.waiting[i], number);
    }
    if (my.noteFor > 0.0) row(nullptr, my.note, 0xFF9070, 140);
}

} // namespace rt4
