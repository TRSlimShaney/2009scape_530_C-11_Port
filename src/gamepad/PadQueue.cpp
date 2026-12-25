// See PadQueue.h.
#include "gamepad/PadQueue.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include "platform/Gamepad.h"
#include "core/HashTable.h"
#include "core/JagString.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadTargets.h"
#include "ui/ComponentPointer.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

constexpr int PadQueue::MOST;

namespace {

// Seconds of doing nothing: two of the server's steps, and one more before it has begun.
const double FINISHED = 1.2, NEVER_BEGAN = 1.8;
const double NOTE_TIME = 2.5;

std::vector<PadQueue::Entry> s_waiting;
PadQueue::Entry s_doing;
bool s_isDoing = false, s_now = false;  // now: without waiting for what is being done
PadQueue::Judge s_judge;
Ref<JagString> s_note;
double s_noteFor = 0.0;
int s_playerX = 0, s_playerY = 0, s_plane = -1;

bool acting() { return PlayerList::self->movementQueueSize > 0 || PlayerList::self->seqId != -1; }

// Between two blows the player only faces the other.
bool fighting() {
    const int who = PlayerList::self->faceEntity;
    if (who == -1) return false;
    if (who < 32768) return who < NpcList::npcs.length() && NpcList::npcs[who] != nullptr;
    return who - 32768 < PlayerList::players.length() && PlayerList::players[who - 32768] != nullptr;
}

// A dialogue, a bank and so on: what the client closes as one.
bool windowOpen() {
    if (InterfaceList::openInterfaces == nullptr) return false;
    for (Ref<ComponentPointer> p = jcast<ComponentPointer>(InterfaceList::openInterfaces->head()); p != nullptr; p = jcast<ComponentPointer>(InterfaceList::openInterfaces->next()))
        if (p->type == 0) return true;
    return false;
}

void note(const Ref<JagString>& op, const char* what) {
    s_note = JagString::concatenate(JArray<Ref<JagString>>{op, JagString::text(what)});
    s_noteFor = NOTE_TIME;
}

bool perform(const PadQueue::Entry& e) { return e.walk ? PadControls::walkTowards(e.x0, e.y0) : PadTargets::perform(e); }

} // namespace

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

bool PadQueue::on() { return PadSettings::now().sky && PadSettings::now().queue && PadControls::playing(); }

bool PadQueue::busy() { return on() && (s_isDoing || !s_waiting.empty() || acting()); }

bool PadQueue::any() { return on() && !s_waiting.empty(); }

void PadQueue::begun(const Entry& e) {
    s_doing = e;
    s_isDoing = true;
    s_now = false;
    s_judge = Judge();
}

void PadQueue::doNow(const Entry& e) {
    s_waiting.assign(1, e);
    s_now = true;
}

void PadQueue::add(const Entry& e) {
    if ((int)s_waiting.size() < MOST) s_waiting.push_back(e);
    else note(e.op, ": the queue is full");
}

void PadQueue::takeBack() {
    if (!s_waiting.empty()) s_waiting.pop_back();
}

void PadQueue::clear() {
    s_waiting.clear();
    s_isDoing = s_now = false;
}

void PadQueue::frame(double seconds) {
    if (!on()) {
        clear();
        s_noteFor = 0.0;
        return;
    }
    s_noteFor = std::max(0.0, s_noteFor - seconds);
    // died, or taken elsewhere: what was planned here is over
    const int x = Camera::originX + PlayerList::self->movementQueueX[0], y = Camera::originY + PlayerList::self->movementQueueY[0];
    if (std::max(std::abs(x - s_playerX), std::abs(y - s_playerY)) > 8 || Player::plane != s_plane) clear();
    s_playerX = x;
    s_playerY = y;
    s_plane = Player::plane;
    if (s_isDoing && s_judge.done(acting() || (s_doing.fight && fighting()), seconds)) s_isDoing = false;
    for (size_t i = 0; i < s_waiting.size();) {
        if (s_waiting[i].rebase(Camera::originX, Camera::originY)) i++;
        else s_waiting.erase(s_waiting.begin() + (std::ptrdiff_t)i);
    }
}

void PadQueue::run() {
    if (!on() || s_waiting.empty()) return;
    if (!s_now && (s_isDoing || windowOpen())) return;
    if (MiniMenu::itemTargetMode == 1 || MiniMenu::isTargeting) return;  // its options would be other ones
    const Entry e = s_waiting.front();
    s_waiting.erase(s_waiting.begin());
    s_now = false;
    if (perform(e)) begun(e);
    else note(e.op, e.walk ? ": no way there" : ": not there any more");
}

void PadQueue::draw(int left, int top) {
    if (!on()) return;
    const int x = left + 8, step = PadDraw::HEIGHT + 3;
    int y = top + 26;
    auto row = [&](const Ref<JagString>& number, const Ref<JagString>& op, int colour, int alpha) {
        const int indent = number != nullptr ? 14 : 0;
        PadDraw::fill(x - 3, y - 1, indent + PadDraw::textWidth(op) + 7, PadDraw::HEIGHT + 2, 0, alpha);
        if (number != nullptr) PadDraw::text(number, x, y, 0xFFC83C);
        PadDraw::text(op, x + indent, y, colour);
        y += step;
    };
    static const Ref<JagString> NOW = JagString::text(">");
    if (s_isDoing) row(NOW, s_doing.op, 0xFFFFFF, 170);
    for (size_t i = 0; i < s_waiting.size(); i++) {
        const Ref<JagString> number = JagString::text(std::to_string(i + 1));
        row(number, s_waiting[i].op, 0xC8C8C8, 110);
        PadTargets::markWaiting(s_waiting[i], number);
    }
    if (s_noteFor > 0.0) row(nullptr, s_note, 0xFF9070, 140);
}

} // namespace rt4
