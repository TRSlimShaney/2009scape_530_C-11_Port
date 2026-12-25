// See PadQueue.h.
#include "rt4/PadQueue.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include "platform/Gamepad.h"
#include "rt4/Camera.h"
#include "rt4/ComponentPointer.h"
#include "rt4/HashTable.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/MiniMenu.h"
#include "rt4/NpcList.h"
#include "rt4/Npc.h"
#include "rt4/PadControls.h"
#include "rt4/PadDraw.h"
#include "rt4/PadSettings.h"
#include "rt4/PadTargets.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"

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
jvm::Ref<JagString> s_note;
double s_noteFor = 0.0;
jint s_playerX = 0, s_playerY = 0, s_plane = -1;

bool acting() { return PlayerList::self->movementQueueSize > 0 || PlayerList::self->seqId != -1; }

// Between two blows the player only faces the other.
bool fighting() {
    const jint who = PlayerList::self->faceEntity;
    if (who == -1) return false;
    if (who < 32768) return who < NpcList::npcs.length() && NpcList::npcs[who] != nullptr;
    return who - 32768 < PlayerList::players.length() && PlayerList::players[who - 32768] != nullptr;
}

// A dialogue, a bank and so on: what the client closes as one.
bool windowOpen() {
    if (InterfaceList::openInterfaces == nullptr) return false;
    for (jvm::Ref<ComponentPointer> p = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->head()); p != nullptr; p = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->next()))
        if (p->type == 0) return true;
    return false;
}

void note(const jvm::Ref<JagString>& op, const char* what) {
    s_note = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{op, JagString::parse(what)});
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

bool PadQueue::Entry::rebase(jint toX, jint toY) {
    const jint dx = originX - toX, dy = originY - toY;
    if (dx == 0 && dy == 0) return true;
    x0 += dx;
    x1 += dx;
    y0 += dy;
    y1 += dy;
    originX = toX;
    originY = toY;
    if (x0 < 0 || y0 < 0 || x0 > 103 || y0 > 103) return false;
    // bits 0 to 13 of a key are its tile
    if (!walk) key = (key & ~(jlong)0x3FFF) | (jlong)((((jint)key & 0x7F) + dx) & 0x7F) | (jlong)((((jint)key >> 7 & 0x7F) + dy) & 0x7F) << 7;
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
    const jint x = Camera::originX + PlayerList::self->movementQueueX[0], y = Camera::originY + PlayerList::self->movementQueueY[0];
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

void PadQueue::draw(jint left, jint top) {
    if (!on()) return;
    const jint x = left + 8, step = PadDraw::HEIGHT + 3;
    jint y = top + 26;
    auto row = [&](const jvm::Ref<JagString>& number, const jvm::Ref<JagString>& op, jint colour, jint alpha) {
        const jint indent = number != nullptr ? 14 : 0;
        PadDraw::fill(x - 3, y - 1, indent + PadDraw::textWidth(op) + 7, PadDraw::HEIGHT + 2, 0, alpha);
        if (number != nullptr) PadDraw::text(number, x, y, 0xFFC83C);
        PadDraw::text(op, x + indent, y, colour);
        y += step;
    };
    static const jvm::Ref<JagString> NOW = JagString::parse(">");
    if (s_isDoing) row(NOW, s_doing.op, 0xFFFFFF, 170);
    for (size_t i = 0; i < s_waiting.size(); i++) {
        const jvm::Ref<JagString> number = JagString::parse(std::to_string(i + 1).c_str());
        row(number, s_waiting[i].op, 0xC8C8C8, 110);
        PadTargets::markWaiting(s_waiting[i], number);
    }
    if (s_noteFor > 0.0) row(nullptr, s_note, 0xFF9070, 140);
}

} // namespace rt4
