// See PadControls.h.
#include "gamepad/PadControls.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "client/client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/JagString.h"
#include "core/MonotonicClock.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"
#include "gamepad/PadKeys.h"
#include "gamepad/PadQueue.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadSky.h"
#include "gamepad/PadTargets.h"
#include "gamepad/PadWheel.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "script/Cs1ScriptRunner.h"
#include "ui/Component.h"
#include "ui/Cross.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"

namespace rt4 {

namespace {

using platform::Gamepad;
using platform::Overlay;

// The camera's units a second with the stick all the way: 2048 to a turn. The arrow keys turn it by 576
// and tilt it by 324. They move the camera, to the right for the right one; the stick moves the view, as
// controllers do.
const double TURN = 900.0, TILT = 450.0;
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
    Camera::yawTarget -= curve(s.x) * TURN * speed * seconds;
    Camera::pitchTarget -= (PadSettings::now().invertTilt ? -1 : 1) * curve(s.y) * TILT * speed * seconds;  // up looks up, which is from lower down
    Camera::clampCameraAngle();
    Protocol::cameraPositionChanged = true;
}

// Walking is by the same clicks on the ground as with the mouse. The server takes a step every 0.6 s, two when
// running, along the last path it was sent.
const double WALK_FROM = 0.35, WALK_UNTIL = 0.2;  // of the stick's way
const int AHEAD = 6, SHORT = 3;                   // steps aimed for, and left when it is time for more
const double TURNED = 0.2;                        // radians
const double SEND_EVERY = 0.25, STUCK_AFTER = 1.3;  // seconds
const int RUN_BUTTON = 750 << 16 | 1;            // the minimap's run orb

// The one of the four directions it mostly leads, up to about 30 degrees off; false for in between.
bool mainWay(double east, double north, int& dx, int& dy) {
    const bool alongX = std::fabs(east) >= std::fabs(north);
    dx = !alongX ? 0 : east > 0 ? 1 : -1;
    dy = alongX ? 0 : north > 0 ? 1 : -1;
    return std::min(std::fabs(east), std::fabs(north)) <= 0.6 * std::max(std::fabs(east), std::fabs(north));
}

bool s_walking = false, s_stepped = false;  // stepped: since the stick was pushed
double s_sinceSent = 0.0, s_sinceStep = 0.0, s_sentAngle = 0.0;
int s_sentX = -1, s_sentY = -1, s_lastX = -1, s_lastY = -1;  // aimed for, and where the player was; on the world's map

void walkTo(int x, int y) {
    s_sinceSent = s_sinceStep = 0.0;
    s_sentX = Camera::originX + x;
    s_sentY = Camera::originY + y;
    const int fromX = PlayerList::self->movementQueueX[0], fromY = PlayerList::self->movementQueueY[0];
    PathFinder::findPath(fromY, 0, 0, false, 0, x, 0, 0, 0, y, fromX);
}

int64_t s_opened = 0;  // the door last opened with this push of the stick: a locked one is tried once

// Which of a loc's options opens it, if it is a door or a gate; -1 if not. By their names: nothing else tells
// one from a chest.
int openOption(int64_t key) {
    if (key == 0) return -1;
    Ref<LocType> type = LocTypeList::get((int)jvm::lushr(key, 32) & 2147483647);
    if (type != nullptr && type->multiLocs != nullptr) type = type->getMultiLoc();
    if (type == nullptr || type->name == nullptr || type->ops == nullptr) return -1;
    std::string name = type->name->toString();
    for (char& c : name) c = (char)std::tolower((unsigned char)c);
    if ((name.find("door") == std::string::npos && name.find("gate") == std::string::npos) || name.find("trapdoor") != std::string::npos) return -1;
    static const Ref<JagString> OPEN = JagString::text("Open");
    for (int i = 0; i < 5; i++)
        if (type->ops[i] != nullptr && type->ops[i]->equalsIgnoreCase(OPEN)) return i;
    return -1;
}

// The closed door between a tile and the next one that way; 0 for none.
int64_t doorAt(int x, int y, int dx, int dy) {
    const int toX = x + dx, toY = y + dy;
    if (toX < 0 || toY < 0 || toX > 103 || toY > 103) return 0;
    const int side = dx < 0 ? 0 : dy > 0 ? 1 : dx > 0 ? 2 : 3;  // a wall's angle: the side of its tile it is on
    const int64_t here = SceneGraph::getWallKey(Player::plane, x, y), there = SceneGraph::getWallKey(Player::plane, toX, toY);
    if (((int)here >> 20 & 3) == side && openOption(here) != -1) return here;
    if (((int)there >> 20 & 3) == ((side + 2) & 3) && openOption(there) != -1) return there;
    const int64_t scenery = SceneGraph::getSceneryKey(Player::plane, toX, toY);
    return ((int)scenery >> 29 & 3) == 2 && openOption(scenery) != -1 ? scenery : 0;
}

// As choosing it from the menu does.
void open(int64_t door) {
    static const int16_t ACTIONS[] = {42, 50, 49, 46, 1001};
    const int size = MiniMenu::size;
    MiniMenu::add(-1, door, JagString::EMPTY, (int)door & 0x7F, ACTIONS[openOption(door)], JagString::EMPTY, (int)door >> 7 & 0x7F);
    if (MiniMenu::size == size) return;
    MiniMenu::doAction(size);
    MiniMenu::size = size;
    Cross::type = 0;  // it would show where the mouse last clicked
}

void walk(double seconds) {
    const Gamepad::Stick s = Gamepad::leftStick();
    const double push = std::sqrt(s.x * s.x + s.y * s.y);
    const int fromX = PlayerList::self->movementQueueX[0], fromY = PlayerList::self->movementQueueY[0];
    if (fromX < 0 || fromY < 0 || fromX > 103 || fromY > 103) return;
    s_sinceSent += seconds;
    s_sinceStep += seconds;
    if (Camera::originX + fromX != s_lastX || Camera::originY + fromY != s_lastY) {
        // led by an action, or the server
        if (!s_walking && s_lastX != -1) PadTargets::facing(Camera::originX + fromX - s_lastX, Camera::originY + fromY - s_lastY);
        s_lastX = Camera::originX + fromX;
        s_lastY = Camera::originY + fromY;
        s_sinceStep = 0.0;
        s_stepped = true;
    }
    if (push < (s_walking ? WALK_UNTIL : WALK_FROM)) {
        // stops here, rather than walking on to where it was aimed; but a flick of the stick, over before the
        // server takes a step, is for one
        if (s_walking && (s_sentX != s_lastX || s_sentY != s_lastY)) {
            int x = fromX, y = fromY;
            if (!s_stepped) PadControls::aim(PathFinder::collisionMaps[Player::plane]->flags, std::cos(s_sentAngle), std::sin(s_sentAngle), 1, x, y);
            walkTo(x, y);
        }
        s_walking = false;
        s_opened = 0;
        return;
    }
    double east, north;
    PadControls::onMap(s.x, s.y, Camera::yawTarget, east, north);
    PadTargets::facing(east, north);
    const double angle = std::atan2(north, east);
    if (s_walking) {
        const double turned = std::fabs(std::remainder(angle - s_sentAngle, 2 * 3.14159265358979));
        const int left = std::max(std::abs(s_sentX - s_lastX), std::abs(s_sentY - s_lastY));
        if (s_sinceSent < SEND_EVERY || (turned < TURNED && left > SHORT && s_sinceStep < STUCK_AFTER)) return;
    }
    int x = fromX, y = fromY;
    PadControls::aim(PathFinder::collisionMaps[Player::plane]->flags, east, north, AHEAD, x, y, [](int tileX, int tileY, int dx, int dy) { return doorAt(tileX, tileY, dx, dy) != 0; });
    // on its way there already, or nowhere to go
    const bool same = s_walking && Camera::originX + x == s_sentX && Camera::originY + y == s_sentY;
    const bool blocked = x == fromX && y == fromY;
    if (blocked && s_walking && !same) walkTo(x, y);
    if (!blocked && (!same || s_sinceStep >= STUCK_AFTER)) walkTo(x, y);
    if (!s_walking) s_stepped = false;
    s_walking = true;
    s_sentAngle = angle;
    if (blocked) {
        s_sentX = s_lastX;
        s_sentY = s_lastY;
        s_sinceSent = 0.0;
        int dx, dy;
        const int64_t door = mainWay(east, north, dx, dy) ? doorAt(fromX, fromY, dx, dy) : 0;
        if (door != 0 && door != s_opened) {
            s_opened = door;
            open(door);
        }
    }
}

// Whether one step can be taken, as PathFinder's search has it.
bool canStep(const JArray<JArray<int>>& flags, int x, int y, int dx, int dy) {
    const int toX = x + dx, toY = y + dy;
    if (toX < 0 || toY < 0 || toX > 103 || toY > 103) return false;
    const int west = 0x12C0108, east = 0x12C0180, south = 0x12C0102, north = 0x12C0120;
    if (dx != 0 && (flags[toX][y] & (dx < 0 ? west : east)) != 0) return false;
    if (dy != 0 && (flags[x][toY] & (dy < 0 ? south : north)) != 0) return false;
    if (dx == 0 || dy == 0) return true;
    const int corner = dx < 0 ? (dy < 0 ? 0x12C010E : 0x12C0138) : (dy < 0 ? 0x12C0183 : 0x12C01E0);
    return (flags[toX][toY] & corner) == 0;
}

// The game's own menu of options, worked as with the mouse: it is held over the row, and clicks it.
int s_option = 0;  // from the top

void point(int x, int y) {
    Mouse::currentMouseX = x;
    Mouse::currentMouseY = y;
}

void moveOption(int way) {
    if (way == Overlay::UP) s_option--;
    if (way == Overlay::DOWN) s_option++;
    s_option = (s_option + MiniMenu::size) % MiniMenu::size;
}

// Whether something was being used on the next target. It no longer is.
// A or B, until it is let go or was held for long: which it does is known only then.
Gamepad::Button s_waitingFor = Gamepad::BUTTONS;
double s_heldFor = 0.0;
int s_takenBack = 0;
PadQueue::Entry s_entry;
const double HOLD = 0.35, HOLD_LONG = 1.0;

void closeOptions() {
    Cs1ScriptRunner::isMenuOpen = false;
    InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
}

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
        if (Cs1ScriptRunner::isMenuOpen) closeOptions();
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
        e.op = MiniMenu::walkText;
        e.x0 = PadSky::x() >> 7;
        e.y0 = PadSky::y() >> 7;
        e.x1 = e.x0 + 1;
        e.y1 = e.y0 + 1;
        e.originX = Camera::originX;
        e.originY = Camera::originY;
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
    if (button == Gamepad::B || button == Gamepad::X) closeOptions();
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
        case Gamepad::RT: ClientProt::sendButtonClick(JagString::EMPTY, -1, 1, RUN_BUTTON); return;
        case Gamepad::RS:
            if (Camera::cameraType != 1) return;
            Camera::yawTarget = 0.0;  // north
            Protocol::cameraPositionChanged = true;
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
    Mouse::pendingClickX = Mouse::currentMouseX.load();
    Mouse::pendingClickY = Mouse::currentMouseY.load();
    Mouse::pendingClickTime = MonotonicClock::currentTimeMillis();
    Mouse::pendingClickButton = button;
}

bool PadControls::cancelUse() {
    if (MiniMenu::isTargeting) {
        MiniMenu::cancelTargeting();
        return true;
    }
    if (MiniMenu::itemTargetMode == 0) return false;
    MiniMenu::itemTargetMode = 0;
    InterfaceList::redraw(InterfaceList::getComponent(MiniMap::selectedComponentId));
    return true;
}

bool PadControls::playing() { return Gamepad::inUse() && client::gameState == 30 && PlayerList::self != nullptr; }

bool PadControls::inWorld() { return playing() && !PadFocus::active(); }

bool PadControls::walkTowards(int x, int y) {
    if (!PathFinder::findPath(PlayerList::self->movementQueueY[0], 0, 0, true, 0, x, 0, 0, 0, y, PlayerList::self->movementQueueX[0])) return false;
    Cross::type = PadTargets::project(x * 128 + 64, y * 128 + 64, 0, Cross::x, Cross::y) ? 1 : 0;
    Cross::milliseconds = 0;
    return true;
}

void PadControls::pointAtOption(int row) {
    point(InterfaceList::menuX + InterfaceList::menuWidth / 2, InterfaceList::menuY + row * 15 + (InterfaceList::useStyledMenu ? 30 : 26));
}

void PadControls::onMap(double stickX, double stickY, double yaw, double& east, double& north) {
    const double angle = yaw * 3.14159265358979 / 1024.0;
    east = stickX * std::cos(angle) - stickY * std::sin(angle);
    north = stickX * std::sin(angle) + stickY * std::cos(angle);
}

void PadControls::aim(const JArray<JArray<int>>& flags, double east, double north, int steps, int& x, int& y,
                      const std::function<bool(int, int, int, int)>& door) {
    const double longest = std::max(std::fabs(east), std::fabs(north));
    if (longest == 0.0) return;
    east /= longest;
    north /= longest;
    double restX = 0.0, restY = 0.0;  // what is left of the way after whole tiles
    for (int i = 0; i < steps; i++) {
        restX += east;
        restY += north;
        int dx = (int)std::lround(restX), dy = (int)std::lround(restY);
        dx = std::max(-1, std::min(dx, 1));
        dy = std::max(-1, std::min(dy, 1));
        if (!canStep(flags, x, y, dx, dy)) {
            int mainX, mainY;
            if (door && mainWay(east, north, mainX, mainY) && !canStep(flags, x, y, mainX, mainY) && door(x, y, mainX, mainY)) return;
            // along whichever side of the way is open, the one it leads to most first. A push almost straight at
            // a wall stops there.
            const int sideX = std::fabs(east) > 0.3 ? (east > 0 ? 1 : -1) : 0, sideY = std::fabs(north) > 0.3 ? (north > 0 ? 1 : -1) : 0;
            const bool xFirst = std::fabs(east) >= std::fabs(north);
            const bool x1 = sideX != 0 && canStep(flags, x, y, sideX, 0), y1 = sideY != 0 && canStep(flags, x, y, 0, sideY);
            if (!x1 && !y1) return;
            const bool alongX = x1 && (xFirst || !y1);
            dx = alongX ? sideX : 0;
            dy = alongX ? 0 : sideY;
            restX = restY = 0.0;
        } else {
            restX -= dx;
            restY -= dy;
        }
        x += dx;
        y += dy;
    }
}

void PadControls::hurt(int damage) {
    if (damage > 0 && PadSettings::now().vibration && Gamepad::inUse()) Gamepad::rumble(0.35f + std::min(damage, 30) / 50.0f, 180);
}

void PadControls::frame(double seconds) {
    seconds = std::min(seconds, 0.1);  // after a long wait
    // at play, and with the camera the player's own rather than a scene's
    const bool playing = client::gameState == 30, ownCamera = playing && Camera::cameraType == 1;
    bool used = false;
    Gamepad::Button button;
    while (Gamepad::next(button)) {
        used = true;
        if (button == Gamepad::MENU) Overlay::toggle();
        else if (Overlay::isOpen()) menuButton(button);
        else if (Cs1ScriptRunner::isMenuOpen) optionsButton(button);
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
        s_walking = false;
        const int way = directionPressed(seconds);
        if (way != -1) Overlay::press((Overlay::Key)way);
    } else if (Cs1ScriptRunner::isMenuOpen && Gamepad::inUse()) {
        s_walking = false;
        moveOption(directionPressed(seconds));
        pointAtOption(s_option);
    } else if (PadKeys::active()) {
        s_walking = false;
        const int way = directionPressed(seconds);
        if (way != -1) PadKeys::move(way);
        PadFocus::frame(seconds, -1);
    } else if (PadWheel::active()) {
        s_walking = false;
        PadWheel::frame();
    } else if (PadFocus::active()) {
        s_walking = false;
        s_option = 0;
        PadFocus::frame(seconds, directionPressed(seconds));
    } else {
        PadFocus::frame(seconds, -1);
        s_option = 0;
        // one still held as the menu opens isn't meant for it
        s_direction = direction();
        s_repeatIn = REPEAT_AFTER;
        if (ownCamera) camera(seconds);
        if (ownCamera && PlayerList::self != nullptr) {
            if (PadSky::on()) s_walking = false;
            else walk(seconds);
        }
        // the pointer isn't over anything while it isn't used
        if (inWorld() && Mouse::instance != nullptr) point(-1, -1);
        if (!PadControls::playing()) PadTargets::forget();
    }
    PadQueue::frame(seconds);
    if (playing) PadSky::frame(seconds, ownCamera && !Overlay::isOpen() && !Cs1ScriptRunner::isMenuOpen && !PadFocus::active() && !PadKeys::active() && !PadWheel::active());
    const Gamepad::Stick left = Gamepad::leftStick(), right = Gamepad::rightStick();
    used = used || left.x != 0.0f || left.y != 0.0f || right.x != 0.0f || right.y != 0.0f;
    if (used && Mouse::instance != nullptr) Mouse::setIdleLoops(0);  // or the server logs the player out
}

} // namespace rt4
