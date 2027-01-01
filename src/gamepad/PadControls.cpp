// See PadControls.h.
#include "gamepad/PadControls.h"

#include <algorithm>
#include <cmath>
#include "client/GameLoop.h"
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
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
#include "ui/TitleScreen.h"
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
    bool map = false;  // the minimap's button is held
    double mapFor = 0.0;
};

namespace {

typedef PadControls::Hidden Hidden;

// The direction held on the D-pad or the left stick, as the menu's key; -1 for none. Of two on the D-pad,
// the one it already was.
int direction(Client& client, Hidden& my) {
    int held = -1;
    for (const auto& d : DPAD)
        if (Gamepad::held(d.button) && (held == -1 || d.key == my.direction)) held = d.key;
    if (held != -1) return held;
    if (client.padFocus.map() && !client.padKeys.active()) return -1;  // the stick moves the map
    const Gamepad::Stick s = Gamepad::leftStick();
    if (std::max(std::fabs(s.x), std::fabs(s.y)) < 0.5f) return -1;
    if (std::fabs(s.y) >= std::fabs(s.x)) return s.y > 0 ? Overlay::UP : Overlay::DOWN;
    return s.x > 0 ? Overlay::RIGHT : Overlay::LEFT;
}

// What it newly is, or is again while it stays held; -1 for neither. The D-pad's presses are taken apart from
// this, with taken().
int directionPressed(Client& client, Hidden& my, double seconds) {
    const int now = direction(client, my);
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

void camera(Client& client, double seconds) {
    const Gamepad::Stick s = Gamepad::rightStick();
    if (s.x == 0.0f && s.y == 0.0f) return;
    const double speed = client.padSettings.now().cameraSpeed / 100.0;
    client.camera.yaw -= curve(s.x) * TURN * speed * seconds;
    client.camera.pitch -= (client.padSettings.now().invertTilt ? -1 : 1) * curve(s.y) * TILT * speed * seconds;  // up looks up, which is from lower down
    client.camera.limitAngles();
    client.gameLoop.isCameraMoved = true;
}

void point(Client& client, int x, int y) {
    client.mouse.moveTo(x, y);
}

void moveOption(Client& client, Hidden& my, int way) {
    if (way == Overlay::UP) my.option--;
    if (way == Overlay::DOWN) my.option++;
    my.option = (my.option + client.miniMenu.size()) % client.miniMenu.size();
}

const double HOLD = 0.35, HOLD_LONG = 1.0;

void waitFor(Hidden& my, Gamepad::Button button) {
    my.waitingFor = button;
    my.heldFor = 0.0;
    my.takenBack = 0;
}

void holding(Client& client, Hidden& my, double seconds) {
    if (my.waitingFor == Gamepad::BUTTONS) return;
    if (!client.padQueue.on()) {
        my.waitingFor = Gamepad::BUTTONS;
        return;
    }
    const bool held = Gamepad::held(my.waitingFor);
    my.heldFor += seconds;
    if (my.waitingFor == Gamepad::A) {
        if (held && my.heldFor < HOLD) return;
        if (held) client.padQueue.doNow(my.entry);
        else client.padQueue.add(my.entry);
        if (client.miniMenu.isOpen) client.miniMenu.close();
        my.waitingFor = Gamepad::BUTTONS;
        return;
    }
    if (held && my.heldFor >= HOLD && my.takenBack == 0) {
        client.padQueue.takeBack();
        my.takenBack = 1;
    }
    if (held && my.heldFor >= HOLD_LONG && my.takenBack == 1) {
        while (client.padQueue.any()) client.padQueue.takeBack();
        my.takenBack = 2;
    }
    if (held) return;
    if (my.takenBack == 0) client.padSky.comeBack();
    my.waitingFor = Gamepad::BUTTONS;
}

void doMain(Client& client, Hidden& my) {
    PadQueue::Entry e;
    const bool target = client.padTargets.any();
    if (!target) {
        if (!client.padSky.away()) return;
        e.walk = true;
        e.op = client.miniMenu.walkText;
        e.x0 = client.padSky.x() >> 7;
        e.y0 = client.padSky.y() >> 7;
        e.x1 = e.x0 + 1;
        e.y1 = e.y0 + 1;
        e.originX = client.camera.originX;
        e.originY = client.camera.originY;
    }
    const bool waits = client.padQueue.on() && (!target || client.padTargets.describe(0, e));
    if (waits && client.padQueue.busy()) {
        my.entry = e;
        waitFor(my, Gamepad::A);
        return;
    }
    if (target) client.padTargets.act();
    else if (!client.padControls.walkTowards(e.x0, e.y0)) return;
    client.padSky.markPress();
    if (waits) client.padQueue.begun(e);
}

void optionsButton(Client& client, Hidden& my, Gamepad::Button button) {
    moveOption(client, my, taken(my, button));
    if (button == Gamepad::A) {
        PadQueue::Entry e;
        const bool waits = client.padQueue.on() && !client.padFocus.active() && client.padTargets.describe(my.option, e);
        if (waits && client.padQueue.busy()) {
            my.entry = e;
            waitFor(my, Gamepad::A);
            return;
        }
        client.padControls.pointAtOption(my.option);
        client.padControls.click(1);
        if (waits) client.padQueue.begun(e);
    }
    if (button == Gamepad::B || button == Gamepad::X) client.miniMenu.close();
}

// The right stick's button turns the view to the north, or held it shows the minimap, where that isn't always there.
bool showsHeldMap() { return ConsoleProfile::isNative() && !ConsoleProfile::hasMapAlways(); }

void turnNorth(Client& client) {
    if (client.camera.mode != Camera::FOLLOW) return;
    client.camera.yaw = 0.0;
    client.gameLoop.isCameraMoved = true;
}

void mapHeld(Client& client, Hidden& my, double seconds, bool playing) {
    if (!my.map) return;
    my.mapFor += seconds;
    if (playing && Gamepad::held(Gamepad::RS)) return;
    my.map = false;
    if (playing && showsHeldMap() && my.mapFor < HOLD) turnNorth(client);
}

void worldButton(Client& client, Hidden& my, Gamepad::Button button) {
    switch (button) {
        case Gamepad::A:
            doMain(client, my);
            return;
        case Gamepad::X:
            client.padTargets.options();
            my.option = 0;
            return;
        case Gamepad::B:
            if (client.padControls.cancelUse()) return;
            if (client.padQueue.any()) waitFor(my, Gamepad::B);
            else client.padSky.comeBack();
            return;
        case Gamepad::LS: client.padSky.toggle(); return;
        case Gamepad::Y: client.padFocus.inventory(); return;
        case Gamepad::LB: client.padTargets.next(-1); return;
        case Gamepad::RB: client.padTargets.next(1); return;
        case Gamepad::VIEW:
            my.view = true;
            my.viewFor = 0.0;
            return;
        case Gamepad::UP:
        case Gamepad::DOWN:
        case Gamepad::LEFT:
        case Gamepad::RIGHT: client.padFocus.shortcut(taken(my, button)); return;
        case Gamepad::RT: ClientProt::sendButtonClick(client, "", -1, 1, RUN_BUTTON); return;
        case Gamepad::RS:
            my.map = true;
            my.mapFor = 0.0;
            if (!showsHeldMap()) turnNorth(client);
            return;
        default: return;
    }
}

void keysButton(Client& client, Hidden& my, Gamepad::Button button) {
    const int way = taken(my, button);
    if (way != -1) client.padKeys.move(way);
    else client.padKeys.button(button);
}

// LT and the D-pad keep what has the focus as a shortcut.
void wheelButton(Client& client, Hidden& my, Gamepad::Button button) {
    const int way = taken(my, button);
    if (way == -1) return;
    if (client.padFocus.active()) client.padFocus.assign(way);
    client.padWheel.cancel();
}

// View: the world map, or held the keyboard for the chat.
void viewHeld(Client& client, Hidden& my, double seconds, bool playing) {
    if (!my.view) return;
    my.viewFor += seconds;
    if (playing && Gamepad::held(Gamepad::VIEW) && my.viewFor < HOLD) return;
    my.view = false;
    if (!playing) return;
    if (my.viewFor >= HOLD) client.padKeys.open();
    else client.padFocus.openTab(PadDraw::string("World Map"), false);
}

} // namespace

PadControls::PadControls(Client& client) : client_(client), hidden(new Hidden()) {}
PadControls::~PadControls() = default;

void PadControls::click(int button) {
    client_.mouse.click(button);
}

bool PadControls::wantsMap() { return hidden->map; }

bool PadControls::cancelUse() {
    if (client_.selection.kind == Selection::NONE) return false;
    client_.selection.cancel();
    return true;
}

bool PadControls::playing() { return Gamepad::inUse() && client_.state == Client::PLAYING && client_.players.self != nullptr; }

bool PadControls::inWorld() { return playing() && !client_.padFocus.active(); }

bool PadControls::walkTowards(int x, int y) {
    if (!client_.pathFinder.walkToOrNear(x, y, PathFinder::CLICK)) return false;
    client_.cross.type = client_.padTargets.project(x * 128 + 64, y * 128 + 64, 0, client_.cross.x, client_.cross.y) ? 1 : 0;
    client_.cross.milliseconds = 0;
    return true;
}

void PadControls::pointAtOption(int row) {
    point(client_, client_.miniMenu.x + client_.miniMenu.width / 2, client_.miniMenu.y + row * 15 + (client_.miniMenu.firstLineY() - 5));
}

void PadControls::hurt(int damage) {
    if (damage > 0 && client_.padSettings.now().vibration && Gamepad::inUse()) Gamepad::rumble(0.35f + std::min(damage, 30) / 50.0f, 180);
}

void PadControls::frame(double seconds) {
    Hidden& my = *hidden;
    seconds = std::min(seconds, 0.1);  // after a long wait
    // at play, and with the camera the player's own rather than a scene's
    const bool playing = client_.state == Client::PLAYING, ownCamera = playing && client_.camera.mode == Camera::FOLLOW;
    client_.padKeys.follow();
    bool used = false;
    Gamepad::Button button;
    while (Gamepad::next(button)) {
        used = true;
        if (client_.titleScreen.isWaiting() && !Overlay::isOpen()) {
            if (button == Gamepad::MENU) client_.titleScreen.begin();
        } else if (button == Gamepad::MENU) Overlay::toggle();
        else if (Overlay::isOpen()) menuButton(my, button);
        else if (client_.miniMenu.isOpen) optionsButton(client_, my, button);
        else if (client_.padKeys.active()) keysButton(client_, my, button);
        else if (client_.padWheel.active()) wheelButton(client_, my, button);
        else if (playing && button == Gamepad::LT) client_.padWheel.open();
        else if (client_.padFocus.active()) client_.padFocus.button(button);
        else if (playing) worldButton(client_, my, button);
    }
    holding(client_, my, seconds);
    viewHeld(client_, my, seconds, playing);
    mapHeld(client_, my, seconds, playing);
    if (!playing) client_.padWheel.cancel();
    if (Overlay::isOpen()) {
        client_.padWalk.stop();
        const int way = directionPressed(client_, my, seconds);
        if (way != -1) Overlay::press((Overlay::Key)way);
    } else if (client_.miniMenu.isOpen && Gamepad::inUse()) {
        client_.padWalk.stop();
        moveOption(client_, my, directionPressed(client_, my, seconds));
        pointAtOption(my.option);
    } else if (client_.padKeys.active()) {
        client_.padWalk.stop();
        const int way = directionPressed(client_, my, seconds);
        if (way != -1) client_.padKeys.move(way);
        client_.padFocus.frame(seconds, -1);
    } else if (client_.padWheel.active()) {
        client_.padWalk.stop();
        client_.padWheel.frame();
    } else if (client_.padFocus.active()) {
        client_.padWalk.stop();
        my.option = 0;
        client_.padFocus.frame(seconds, directionPressed(client_, my, seconds));
    } else {
        client_.padFocus.frame(seconds, -1);
        my.option = 0;
        // one still held as the menu opens isn't meant for it
        my.direction = direction(client_, my);
        my.repeatIn = REPEAT_AFTER;
        if (ownCamera) camera(client_, seconds);
        if (ownCamera && client_.players.self != nullptr) {
            if (client_.padSky.on()) client_.padWalk.stop();
            else client_.padWalk.frame(seconds);
        }
        // the pointer isn't over anything while it isn't used
        if (inWorld()) point(client_, -1, -1);
        if (!client_.padControls.playing()) client_.padTargets.forget();
    }
    client_.padQueue.frame(seconds);
    if (playing) client_.padSky.frame(seconds, ownCamera && !Overlay::isOpen() && !client_.miniMenu.isOpen && !client_.padFocus.active() && !client_.padKeys.active() && !client_.padWheel.active());
    const Gamepad::Stick left = Gamepad::leftStick(), right = Gamepad::rightStick();
    used = used || left.x != 0.0f || left.y != 0.0f || right.x != 0.0f || right.y != 0.0f;
    if (used) client_.mouse.idleLoops = 0;  // or the server logs the player out
}

} // namespace rt4
