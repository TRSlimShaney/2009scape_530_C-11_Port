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

const struct { Gamepad::Button button; Overlay::Key key; } DPAD[] = {
    {Gamepad::UP, Overlay::UP}, {Gamepad::DOWN, Overlay::DOWN}, {Gamepad::LEFT, Overlay::LEFT}, {Gamepad::RIGHT, Overlay::RIGHT}};

} // namespace

struct PadControls::Hidden {
    int direction = -1;  // the Overlay::Key held
    double repeatIn = 0.0;
    // The game's own menu of options, worked as with the mouse: it is held over the row, and clicks it.
    int option = 0;  // from the top
    // A or B, until it is let go or was held for long: which it does is known only then.
    Gamepad::Button waitingFor = Gamepad::BUTTONS;
    double heldFor = 0.0;
    int takenBack = 0;
    PadQueue::Entry entry;
    bool view = false;  // pressed, and not known yet for what
    double viewFor = 0.0;
};

namespace {

typedef PadControls::Hidden Hidden;

// The direction held on the D-pad or the left stick, as the menu's key; -1 for none. Of two on the D-pad,
// the one it already was.
int direction(Hidden& my) {
    int held = -1;
    for (const auto& d : DPAD)
        if (Gamepad::held(d.button) && (held == -1 || d.key == my.direction)) held = d.key;
    if (held != -1) return held;
    if (theClient().padFocus.map() && !theClient().padKeys.active()) return -1;  // the stick moves the map
    const Gamepad::Stick s = Gamepad::leftStick();
    if (std::max(std::fabs(s.x), std::fabs(s.y)) < 0.5f) return -1;
    if (std::fabs(s.y) >= std::fabs(s.x)) return s.y > 0 ? Overlay::UP : Overlay::DOWN;
    return s.x > 0 ? Overlay::RIGHT : Overlay::LEFT;
}

// What it newly is, or is again while it stays held; -1 for neither. The D-pad's presses are taken apart from
// this, with taken().
int directionPressed(Hidden& my, double seconds) {
    const int now = direction(my);
    if (now != my.direction) {
        my.direction = now;
        my.repeatIn = REPEAT_AFTER;
        return now;
    }
    if (now == -1 || (my.repeatIn -= seconds) > 0) return -1;
    my.repeatIn += REPEAT_EVERY;
    return now;
}

// The direction of a press of the D-pad; -1 for another button. By the press, not by what is held at each frame:
// two quick ones can both fall between frames.
int taken(Hidden& my, Gamepad::Button button) {
    for (const auto& d : DPAD) {
        if (button != d.button) continue;
        my.direction = d.key;
        my.repeatIn = REPEAT_AFTER;
        return d.key;
    }
    return -1;
}

void menuButton(Hidden& my, Gamepad::Button button) {
    if (button == Gamepad::A) Overlay::press(Overlay::ENTER);
    if (button == Gamepad::B) Overlay::press(Overlay::BACK);
    const int way = taken(my, button);
    if (way != -1) Overlay::press((Overlay::Key)way);
}

// Slow for a small push, for aiming, and as fast as it goes at the end.
double curve(float v) { return v * std::fabs(v); }

void camera(double seconds) {
    const Gamepad::Stick s = Gamepad::rightStick();
    if (s.x == 0.0f && s.y == 0.0f) return;
    const double speed = theClient().padSettings.now().cameraSpeed / 100.0;
    theClient().camera.yaw -= curve(s.x) * TURN * speed * seconds;
    theClient().camera.pitch -= (theClient().padSettings.now().invertTilt ? -1 : 1) * curve(s.y) * TILT * speed * seconds;  // up looks up, which is from lower down
    theClient().camera.limitAngles();
    theClient().gameLoop.isCameraMoved = true;
}

void point(int x, int y) {
    theClient().mouse.moveTo(x, y);
}

void moveOption(Hidden& my, int way) {
    if (way == Overlay::UP) my.option--;
    if (way == Overlay::DOWN) my.option++;
    my.option = (my.option + theClient().miniMenu.size()) % theClient().miniMenu.size();
}

const double HOLD = 0.35, HOLD_LONG = 1.0;

void waitFor(Hidden& my, Gamepad::Button button) {
    my.waitingFor = button;
    my.heldFor = 0.0;
    my.takenBack = 0;
}

void holding(Hidden& my, double seconds) {
    if (my.waitingFor == Gamepad::BUTTONS) return;
    if (!theClient().padQueue.on()) {
        my.waitingFor = Gamepad::BUTTONS;
        return;
    }
    const bool held = Gamepad::held(my.waitingFor);
    my.heldFor += seconds;
    if (my.waitingFor == Gamepad::A) {
        if (held && my.heldFor < HOLD) return;
        if (held) theClient().padQueue.doNow(my.entry);
        else theClient().padQueue.add(my.entry);
        if (theClient().miniMenu.isOpen) theClient().miniMenu.close();
        my.waitingFor = Gamepad::BUTTONS;
        return;
    }
    if (held && my.heldFor >= HOLD && my.takenBack == 0) {
        theClient().padQueue.takeBack();
        my.takenBack = 1;
    }
    if (held && my.heldFor >= HOLD_LONG && my.takenBack == 1) {
        while (theClient().padQueue.any()) theClient().padQueue.takeBack();
        my.takenBack = 2;
    }
    if (held) return;
    if (my.takenBack == 0) theClient().padSky.comeBack();
    my.waitingFor = Gamepad::BUTTONS;
}

void doMain(Hidden& my) {
    PadQueue::Entry e;
    const bool target = theClient().padTargets.any();
    if (!target) {
        if (!theClient().padSky.away()) return;
        e.walk = true;
        e.op = theClient().miniMenu.walkText;
        e.x0 = theClient().padSky.x() >> 7;
        e.y0 = theClient().padSky.y() >> 7;
        e.x1 = e.x0 + 1;
        e.y1 = e.y0 + 1;
        e.originX = theClient().camera.originX;
        e.originY = theClient().camera.originY;
    }
    const bool waits = theClient().padQueue.on() && (!target || theClient().padTargets.describe(0, e));
    if (waits && theClient().padQueue.busy()) {
        my.entry = e;
        waitFor(my, Gamepad::A);
        return;
    }
    if (target) theClient().padTargets.act();
    else if (!theClient().padControls.walkTowards(e.x0, e.y0)) return;
    if (waits) theClient().padQueue.begun(e);
}

void optionsButton(Hidden& my, Gamepad::Button button) {
    moveOption(my, taken(my, button));
    if (button == Gamepad::A) {
        PadQueue::Entry e;
        const bool waits = theClient().padQueue.on() && !theClient().padFocus.active() && theClient().padTargets.describe(my.option, e);
        if (waits && theClient().padQueue.busy()) {
            my.entry = e;
            waitFor(my, Gamepad::A);
            return;
        }
        theClient().padControls.pointAtOption(my.option);
        theClient().padControls.click(1);
        if (waits) theClient().padQueue.begun(e);
    }
    if (button == Gamepad::B || button == Gamepad::X) theClient().miniMenu.close();
}

void worldButton(Hidden& my, Gamepad::Button button) {
    switch (button) {
        case Gamepad::A:
            doMain(my);
            return;
        case Gamepad::X:
            theClient().padTargets.options();
            my.option = 0;
            return;
        case Gamepad::B:
            if (theClient().padControls.cancelUse()) return;
            if (theClient().padQueue.any()) waitFor(my, Gamepad::B);
            else theClient().padSky.comeBack();
            return;
        case Gamepad::LS: theClient().padSky.toggle(); return;
        case Gamepad::Y: theClient().padFocus.inventory(); return;
        case Gamepad::LB: theClient().padTargets.next(-1); return;
        case Gamepad::RB: theClient().padTargets.next(1); return;
        case Gamepad::VIEW:
            my.view = true;
            my.viewFor = 0.0;
            return;
        case Gamepad::UP:
        case Gamepad::DOWN:
        case Gamepad::LEFT:
        case Gamepad::RIGHT: theClient().padFocus.shortcut(taken(my, button)); return;
        case Gamepad::RT: ClientProt::sendButtonClick("", -1, 1, RUN_BUTTON); return;
        case Gamepad::RS:
            if (theClient().camera.mode != Camera::FOLLOW) return;
            theClient().camera.yaw = 0.0;  // north
            theClient().gameLoop.isCameraMoved = true;
            return;
        default: return;
    }
}

void keysButton(Hidden& my, Gamepad::Button button) {
    const int way = taken(my, button);
    if (way != -1) theClient().padKeys.move(way);
    else theClient().padKeys.button(button);
}

// LT and the D-pad keep what has the focus as a shortcut.
void wheelButton(Hidden& my, Gamepad::Button button) {
    const int way = taken(my, button);
    if (way == -1) return;
    if (theClient().padFocus.active()) theClient().padFocus.assign(way);
    theClient().padWheel.cancel();
}

// View: the world map, or held the keyboard for the chat.
void viewHeld(Hidden& my, double seconds, bool playing) {
    if (!my.view) return;
    my.viewFor += seconds;
    if (playing && Gamepad::held(Gamepad::VIEW) && my.viewFor < HOLD) return;
    my.view = false;
    if (!playing) return;
    if (my.viewFor >= HOLD) theClient().padKeys.open();
    else theClient().padFocus.openTab(PadDraw::string("World Map"), false);
}

} // namespace

PadControls::PadControls() : hidden(new Hidden()) {}
PadControls::~PadControls() = default;

void PadControls::click(int button) {
    theClient().mouse.click(button);
}

bool PadControls::cancelUse() {
    if (theClient().selection.kind == Selection::NONE) return false;
    theClient().selection.cancel();
    return true;
}

bool PadControls::playing() { return Gamepad::inUse() && theClient().state == Client::PLAYING && theClient().players.self != nullptr; }

bool PadControls::inWorld() { return playing() && !theClient().padFocus.active(); }

bool PadControls::walkTowards(int x, int y) {
    if (!theClient().pathFinder.walkToOrNear(x, y, PathFinder::CLICK)) return false;
    theClient().cross.type = theClient().padTargets.project(x * 128 + 64, y * 128 + 64, 0, theClient().cross.x, theClient().cross.y) ? 1 : 0;
    theClient().cross.milliseconds = 0;
    return true;
}

void PadControls::pointAtOption(int row) {
    point(theClient().miniMenu.x + theClient().miniMenu.width / 2, theClient().miniMenu.y + row * 15 + (theClient().miniMenu.firstLineY() - 5));
}

void PadControls::hurt(int damage) {
    if (damage > 0 && theClient().padSettings.now().vibration && Gamepad::inUse()) Gamepad::rumble(0.35f + std::min(damage, 30) / 50.0f, 180);
}

void PadControls::frame(double seconds) {
    Hidden& my = *hidden;
    seconds = std::min(seconds, 0.1);  // after a long wait
    // at play, and with the camera the player's own rather than a scene's
    const bool playing = theClient().state == Client::PLAYING, ownCamera = playing && theClient().camera.mode == Camera::FOLLOW;
    bool used = false;
    Gamepad::Button button;
    while (Gamepad::next(button)) {
        used = true;
        if (button == Gamepad::MENU) Overlay::toggle();
        else if (Overlay::isOpen()) menuButton(my, button);
        else if (theClient().miniMenu.isOpen) optionsButton(my, button);
        else if (theClient().padKeys.active()) keysButton(my, button);
        else if (theClient().padWheel.active()) wheelButton(my, button);
        else if (playing && button == Gamepad::LT) theClient().padWheel.open();
        else if (theClient().padFocus.active()) theClient().padFocus.button(button);
        else if (playing) worldButton(my, button);
    }
    holding(my, seconds);
    viewHeld(my, seconds, playing);
    if (!playing) theClient().padWheel.cancel();
    if (Overlay::isOpen()) {
        theClient().padWalk.stop();
        const int way = directionPressed(my, seconds);
        if (way != -1) Overlay::press((Overlay::Key)way);
    } else if (theClient().miniMenu.isOpen && Gamepad::inUse()) {
        theClient().padWalk.stop();
        moveOption(my, directionPressed(my, seconds));
        pointAtOption(my.option);
    } else if (theClient().padKeys.active()) {
        theClient().padWalk.stop();
        const int way = directionPressed(my, seconds);
        if (way != -1) theClient().padKeys.move(way);
        theClient().padFocus.frame(seconds, -1);
    } else if (theClient().padWheel.active()) {
        theClient().padWalk.stop();
        theClient().padWheel.frame();
    } else if (theClient().padFocus.active()) {
        theClient().padWalk.stop();
        my.option = 0;
        theClient().padFocus.frame(seconds, directionPressed(my, seconds));
    } else {
        theClient().padFocus.frame(seconds, -1);
        my.option = 0;
        // one still held as the menu opens isn't meant for it
        my.direction = direction(my);
        my.repeatIn = REPEAT_AFTER;
        if (ownCamera) camera(seconds);
        if (ownCamera && theClient().players.self != nullptr) {
            if (theClient().padSky.on()) theClient().padWalk.stop();
            else theClient().padWalk.frame(seconds);
        }
        // the pointer isn't over anything while it isn't used
        if (inWorld()) point(-1, -1);
        if (!theClient().padControls.playing()) theClient().padTargets.forget();
    }
    theClient().padQueue.frame(seconds);
    if (playing) theClient().padSky.frame(seconds, ownCamera && !Overlay::isOpen() && !theClient().miniMenu.isOpen && !theClient().padFocus.active() && !theClient().padKeys.active() && !theClient().padWheel.active());
    const Gamepad::Stick left = Gamepad::leftStick(), right = Gamepad::rightStick();
    used = used || left.x != 0.0f || left.y != 0.0f || right.x != 0.0f || right.y != 0.0f;
    if (used) theClient().mouse.idleLoops = 0;  // or the server logs the player out
}

} // namespace rt4
