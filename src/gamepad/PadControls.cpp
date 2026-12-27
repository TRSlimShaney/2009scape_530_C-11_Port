// See PadControls.h.
#include "gamepad/PadControls.h"

#include <algorithm>
#include <cmath>
#include "client/GameLoop.h"
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "client/Client.h"
#include "core/Text.h"
#include "core/MonotonicClock.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"
#include "gamepad/PadKeys.h"
#include "gamepad/PadQueue.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadSky.h"
#include "gamepad/PadTargets.h"
#include "gamepad/PadWalk.h"
#include "gamepad/PadWheel.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Cross.h"
#include "ui/MenuActions.h"
#include "ui/MiniMenu.h"
#include "ui/Selection.h"
#include "ui/Mouse.h"
#include "world/Camera.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

using platform::Gamepad;
using platform::Overlay;

// The camera's units a second with the stick all the way: 2048 to a turn. The arrow keys turn it by 576
// and tilt it by 324. They move the camera, to the right for the right one; the stick moves the view, as
// controllers do.
const double TURN = 900.0, TILT = 450.0;
const int RUN_BUTTON = 750 << 16 | 1;                 // the minimap's run orb
const double REPEAT_AFTER = 0.4, REPEAT_EVERY = 0.12;  // seconds, for a direction held in the menu

int s_direction = -1;  // the Overlay::Key held
double s_repeatIn = 0.0;

const struct { Gamepad::Button button; Overlay::Key key; } DPAD[] = {
    {Gamepad::UP, Overlay::UP}, {Gamepad::DOWN, Overlay::DOWN}, {Gamepad::LEFT, Overlay::LEFT}, {Gamepad::RIGHT, Overlay::RIGHT}};

// The direction held on the D-pad or the left stick, as the menu's key; -1 for none. Of two on the D-pad,
// the one it already was.
int direction() {
    int held = -1;
    for (const auto& d : DPAD)
        if (Gamepad::held(d.button) && (held == -1 || d.key == s_direction)) held = d.key;
    if (held != -1) return held;
    if (PadFocus::map() && !PadKeys::active()) return -1;  // the stick moves the map
    const Gamepad::Stick s = Gamepad::leftStick();
    if (std::max(std::fabs(s.x), std::fabs(s.y)) < 0.5f) return -1;
    if (std::fabs(s.y) >= std::fabs(s.x)) return s.y > 0 ? Overlay::UP : Overlay::DOWN;
    return s.x > 0 ? Overlay::RIGHT : Overlay::LEFT;
}

// What it newly is, or is again while it stays held; -1 for neither. The D-pad's presses are taken apart from
// this, with taken().
int directionPressed(double seconds) {
    const int now = direction();
    if (now != s_direction) {
        s_direction = now;
        s_repeatIn = REPEAT_AFTER;
        return now;
    }
    if (now == -1 || (s_repeatIn -= seconds) > 0) return -1;
    s_repeatIn += REPEAT_EVERY;
    return now;
}

// The direction of a press of the D-pad; -1 for another button. By the press, not by what is held at each frame:
// two quick ones can both fall between frames.
int taken(Gamepad::Button button) {
    for (const auto& d : DPAD) {
        if (button != d.button) continue;
        s_direction = d.key;
        s_repeatIn = REPEAT_AFTER;
        return d.key;
    }
    return -1;
}

void menuButton(Gamepad::Button button) {
    if (button == Gamepad::A) Overlay::press(Overlay::ENTER);
    if (button == Gamepad::B) Overlay::press(Overlay::BACK);
    const int way = taken(button);
    if (way != -1) Overlay::press((Overlay::Key)way);
}

// Slow for a small push, for aiming, and as fast as it goes at the end.
double curve(float v) { return v * std::fabs(v); }

void camera(double seconds) {
    const Gamepad::Stick s = Gamepad::rightStick();
    if (s.x == 0.0f && s.y == 0.0f) return;
    const double speed = PadSettings::now().cameraSpeed / 100.0;
    theClient().camera.yaw -= curve(s.x) * TURN * speed * seconds;
    theClient().camera.pitch -= (PadSettings::now().invertTilt ? -1 : 1) * curve(s.y) * TILT * speed * seconds;  // up looks up, which is from lower down
    theClient().camera.limitAngles();
    theClient().gameLoop.isCameraMoved = true;
}

// The game's own menu of options, worked as with the mouse: it is held over the row, and clicks it.
int s_option = 0;  // from the top

void point(int x, int y) {
    theClient().mouse.moveTo(x, y);
}

void moveOption(int way) {
    if (way == Overlay::UP) s_option--;
    if (way == Overlay::DOWN) s_option++;
    s_option = (s_option + theClient().miniMenu.size()) % theClient().miniMenu.size();
}

// A or B, until it is let go or was held for long: which it does is known only then.
Gamepad::Button s_waitingFor = Gamepad::BUTTONS;
double s_heldFor = 0.0;
int s_takenBack = 0;
PadQueue::Entry s_entry;
const double HOLD = 0.35, HOLD_LONG = 1.0;

void waitFor(Gamepad::Button button) {
    s_waitingFor = button;
    s_heldFor = 0.0;
    s_takenBack = 0;
}

void holding(double seconds) {
    if (s_waitingFor == Gamepad::BUTTONS) return;
    if (!PadQueue::on()) {
        s_waitingFor = Gamepad::BUTTONS;
        return;
    }
    const bool held = Gamepad::held(s_waitingFor);
    s_heldFor += seconds;
    if (s_waitingFor == Gamepad::A) {
        if (held && s_heldFor < HOLD) return;
        if (held) PadQueue::doNow(s_entry);
        else PadQueue::add(s_entry);
        if (theClient().miniMenu.isOpen) theClient().miniMenu.close();
        s_waitingFor = Gamepad::BUTTONS;
        return;
    }
    if (held && s_heldFor >= HOLD && s_takenBack == 0) {
        PadQueue::takeBack();
        s_takenBack = 1;
    }
    if (held && s_heldFor >= HOLD_LONG && s_takenBack == 1) {
        while (PadQueue::any()) PadQueue::takeBack();
        s_takenBack = 2;
    }
    if (held) return;
    if (s_takenBack == 0) PadSky::comeBack();
    s_waitingFor = Gamepad::BUTTONS;
}

void doMain() {
    PadQueue::Entry e;
    const bool target = PadTargets::any();
    if (!target) {
        if (!PadSky::away()) return;
        e.walk = true;
        e.op = theClient().miniMenu.walkText;
        e.x0 = PadSky::x() >> 7;
        e.y0 = PadSky::y() >> 7;
        e.x1 = e.x0 + 1;
        e.y1 = e.y0 + 1;
        e.originX = theClient().camera.originX;
        e.originY = theClient().camera.originY;
    }
    const bool waits = PadQueue::on() && (!target || PadTargets::describe(0, e));
    if (waits && PadQueue::busy()) {
        s_entry = e;
        waitFor(Gamepad::A);
        return;
    }
    if (target) PadTargets::act();
    else if (!PadControls::walkTowards(e.x0, e.y0)) return;
    if (waits) PadQueue::begun(e);
}

void optionsButton(Gamepad::Button button) {
    moveOption(taken(button));
    if (button == Gamepad::A) {
        PadQueue::Entry e;
        const bool waits = PadQueue::on() && !PadFocus::active() && PadTargets::describe(s_option, e);
        if (waits && PadQueue::busy()) {
            s_entry = e;
            waitFor(Gamepad::A);
            return;
        }
        PadControls::pointAtOption(s_option);
        PadControls::click(1);
        if (waits) PadQueue::begun(e);
    }
    if (button == Gamepad::B || button == Gamepad::X) theClient().miniMenu.close();
}

bool s_view = false;  // pressed, and not known yet for what
double s_viewFor = 0.0;

void worldButton(Gamepad::Button button) {
    switch (button) {
        case Gamepad::A:
            doMain();
            return;
        case Gamepad::X:
            PadTargets::options();
            s_option = 0;
            return;
        case Gamepad::B:
            if (PadControls::cancelUse()) return;
            if (PadQueue::any()) waitFor(Gamepad::B);
            else PadSky::comeBack();
            return;
        case Gamepad::LS: PadSky::toggle(); return;
        case Gamepad::Y: PadFocus::inventory(); return;
        case Gamepad::LB: PadTargets::next(-1); return;
        case Gamepad::RB: PadTargets::next(1); return;
        case Gamepad::VIEW:
            s_view = true;
            s_viewFor = 0.0;
            return;
        case Gamepad::UP:
        case Gamepad::DOWN:
        case Gamepad::LEFT:
        case Gamepad::RIGHT: PadFocus::shortcut(taken(button)); return;
        case Gamepad::RT: ClientProt::sendButtonClick("", -1, 1, RUN_BUTTON); return;
        case Gamepad::RS:
            if (theClient().camera.mode != Camera::FOLLOW) return;
            theClient().camera.yaw = 0.0;  // north
            theClient().gameLoop.isCameraMoved = true;
            return;
        default: return;
    }
}

void keysButton(Gamepad::Button button) {
    const int way = taken(button);
    if (way != -1) PadKeys::move(way);
    else PadKeys::button(button);
}

// LT and the D-pad keep what has the focus as a shortcut.
void wheelButton(Gamepad::Button button) {
    const int way = taken(button);
    if (way == -1) return;
    if (PadFocus::active()) PadFocus::assign(way);
    PadWheel::cancel();
}

// View: the world map, or held the keyboard for the chat.
void viewHeld(double seconds, bool playing) {
    if (!s_view) return;
    s_viewFor += seconds;
    if (playing && Gamepad::held(Gamepad::VIEW) && s_viewFor < HOLD) return;
    s_view = false;
    if (!playing) return;
    if (s_viewFor >= HOLD) PadKeys::open();
    else PadFocus::openTab(PadDraw::string("World Map"), false);
}

} // namespace

void PadControls::click(int button) {
    theClient().mouse.click(button);
}

bool PadControls::cancelUse() {
    if (theClient().selection.kind == Selection::NONE) return false;
    theClient().selection.cancel();
    return true;
}

bool PadControls::playing() { return Gamepad::inUse() && theClient().state == Client::PLAYING && theClient().players.self != nullptr; }

bool PadControls::inWorld() { return playing() && !PadFocus::active(); }

bool PadControls::walkTowards(int x, int y) {
    if (!theClient().pathFinder.walkToOrNear(x, y, PathFinder::CLICK)) return false;
    theClient().cross.type = PadTargets::project(x * 128 + 64, y * 128 + 64, 0, theClient().cross.x, theClient().cross.y) ? 1 : 0;
    theClient().cross.milliseconds = 0;
    return true;
}

void PadControls::pointAtOption(int row) {
    point(theClient().miniMenu.x + theClient().miniMenu.width / 2, theClient().miniMenu.y + row * 15 + (theClient().miniMenu.firstLineY() - 5));
}

void PadControls::hurt(int damage) {
    if (damage > 0 && PadSettings::now().vibration && Gamepad::inUse()) Gamepad::rumble(0.35f + std::min(damage, 30) / 50.0f, 180);
}

void PadControls::frame(double seconds) {
    seconds = std::min(seconds, 0.1);  // after a long wait
    // at play, and with the camera the player's own rather than a scene's
    const bool playing = theClient().state == Client::PLAYING, ownCamera = playing && theClient().camera.mode == Camera::FOLLOW;
    bool used = false;
    Gamepad::Button button;
    while (Gamepad::next(button)) {
        used = true;
        if (button == Gamepad::MENU) Overlay::toggle();
        else if (Overlay::isOpen()) menuButton(button);
        else if (theClient().miniMenu.isOpen) optionsButton(button);
        else if (PadKeys::active()) keysButton(button);
        else if (PadWheel::active()) wheelButton(button);
        else if (playing && button == Gamepad::LT) PadWheel::open();
        else if (PadFocus::active()) PadFocus::button(button);
        else if (playing) worldButton(button);
    }
    holding(seconds);
    viewHeld(seconds, playing);
    if (!playing) PadWheel::cancel();
    if (Overlay::isOpen()) {
        PadWalk::stop();
        const int way = directionPressed(seconds);
        if (way != -1) Overlay::press((Overlay::Key)way);
    } else if (theClient().miniMenu.isOpen && Gamepad::inUse()) {
        PadWalk::stop();
        moveOption(directionPressed(seconds));
        pointAtOption(s_option);
    } else if (PadKeys::active()) {
        PadWalk::stop();
        const int way = directionPressed(seconds);
        if (way != -1) PadKeys::move(way);
        PadFocus::frame(seconds, -1);
    } else if (PadWheel::active()) {
        PadWalk::stop();
        PadWheel::frame();
    } else if (PadFocus::active()) {
        PadWalk::stop();
        s_option = 0;
        PadFocus::frame(seconds, directionPressed(seconds));
    } else {
        PadFocus::frame(seconds, -1);
        s_option = 0;
        // one still held as the menu opens isn't meant for it
        s_direction = direction();
        s_repeatIn = REPEAT_AFTER;
        if (ownCamera) camera(seconds);
        if (ownCamera && theClient().players.self != nullptr) {
            if (PadSky::on()) PadWalk::stop();
            else PadWalk::frame(seconds);
        }
        // the pointer isn't over anything while it isn't used
        if (inWorld()) point(-1, -1);
        if (!PadControls::playing()) PadTargets::forget();
    }
    PadQueue::frame(seconds);
    if (playing) PadSky::frame(seconds, ownCamera && !Overlay::isOpen() && !theClient().miniMenu.isOpen && !PadFocus::active() && !PadKeys::active() && !PadWheel::active());
    const Gamepad::Stick left = Gamepad::leftStick(), right = Gamepad::rightStick();
    used = used || left.x != 0.0f || left.y != 0.0f || right.x != 0.0f || right.y != 0.0f;
    if (used) theClient().mouse.idleLoops = 0;  // or the server logs the player out
}

} // namespace rt4
