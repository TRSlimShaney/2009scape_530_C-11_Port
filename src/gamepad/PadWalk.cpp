#include "gamepad/PadWalk.h"

#include "client/Client.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>

#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadTargets.h"
#include "platform/Gamepad.h"
#include "ui/Cross.h"
#include "ui/MenuActions.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/MapLocs.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

using platform::Gamepad;

// Walking is by the same clicks on the ground as with the mouse. The server takes a step every 0.6 s, two when
// running, along the last path it was sent. So it is sent the next step each time it has taken one, and never more: the
// player goes where the stick points now, and stops with it.
const double WALK_FROM = 0.35, WALK_UNTIL = 0.2;  // of the stick's way
const int WALKING = 1, RUNNING = 2;               // steps aimed for. With only one left, the server doesn't run
const int RUN_VARP = 173;                         // 1 while running is on
const double TURNED = 0.2;                        // radians
const double SEND_EVERY = 0.25, STUCK_AFTER = 1.3;  // seconds

// The one of the four directions it mostly leads, up to about 30 degrees off; false for in between.
bool mainWay(double east, double north, int& dx, int& dy) {
    const bool alongX = std::fabs(east) >= std::fabs(north);
    dx = !alongX ? 0 : east > 0 ? 1 : -1;
    dy = alongX ? 0 : north > 0 ? 1 : -1;
    return std::min(std::fabs(east), std::fabs(north)) <= 0.6 * std::max(std::fabs(east), std::fabs(north));
}

// Whether one step can be taken, as PathFinder's search has it.
bool canStep(const Grid<int>& flags, int x, int y, int dx, int dy) {
    const int toX = x + dx, toY = y + dy;
    if (toX < 0 || toY < 0 || toX > 103 || toY > 103) return false;
    const int west = CollisionMap::FROM_EAST, east = CollisionMap::FROM_WEST, south = CollisionMap::FROM_NORTH, north = CollisionMap::FROM_SOUTH;
    if (dx != 0 && (flags.at(toX, y) & (dx < 0 ? west : east)) != 0) return false;
    if (dy != 0 && (flags.at(x, toY) & (dy < 0 ? south : north)) != 0) return false;
    if (dx == 0 || dy == 0) return true;
    const int corner = dx < 0 ? (dy < 0 ? CollisionMap::SOUTH_WEST_TILE : CollisionMap::NORTH_WEST_TILE) : (dy < 0 ? CollisionMap::SOUTH_EAST_TILE : CollisionMap::NORTH_EAST_TILE);
    return (flags.at(toX, toY) & corner) == 0;
}

} // namespace

struct PadWalk::Hidden {
    bool walking = false, stepped = false;  // stepped: since the stick was pushed
    double sinceSent = 0.0, sinceStep = 0.0, sentAngle = 0.0;
    int sentX = -1, sentY = -1, lastX = -1, lastY = -1;  // aimed for, and where the player was; on the world's map
    int64_t opened = 0;  // the door last opened with this push of the stick: a locked one is tried once
};

namespace {

typedef PadWalk::Hidden Hidden;

void walkTo(Client& client, Hidden& my, int x, int y) {
    my.sinceSent = my.sinceStep = 0.0;
    my.sentX = client.camera.originX + x;
    my.sentY = client.camera.originY + y;
    const int fromX = client.players.self->steps[0].x, fromY = client.players.self->steps[0].y;
    if (!client.pathFinder.walkTo(x, y, PathFinder::CLICK)) return;
    // The flag on the minimap stands on the next tile, also when running
    const PathFinder::Turn& first = client.pathFinder.path.back();
    client.miniMap.flagX = fromX + std::max(-1, std::min(first.x - fromX, 1));
    client.miniMap.flagY = fromY + std::max(-1, std::min(first.y - fromY, 1));
}

// Which of a loc's options opens it, if it is a door or a gate; -1 if not. By their names: nothing else tells
// one from a chest.
int openOption(Client& client, int64_t key) {
    if (key == 0) return -1;
    Ref<LocType> type = client.locTypes.get((int)ushr64(key, 32) & 2147483647);
    if (type != nullptr && type->variants) type = type->getVariant(client);
    if (type == nullptr || type->name == nullptr || type->ops.empty()) return -1;
    std::string name = type->name.toUtf8();
    for (char& c : name) c = (char)std::tolower((unsigned char)c);
    if ((name.find("door") == std::string::npos && name.find("gate") == std::string::npos) || name.find("trapdoor") != std::string::npos) return -1;
    static const Text OPEN = "Open";
    for (int i = 0; i < 5; i++)
        if (type->ops.at(i) != nullptr && type->ops.at(i).equalsIgnoreCase(OPEN)) return i;
    return -1;
}

// The closed door between a tile and the next one that way; 0 for none, or if it is for the player to open.
int64_t doorAt(Client& client, int x, int y, int dx, int dy) {
    const int toX = x + dx, toY = y + dy;
    if (!client.padSettings.opensDoors() || toX < 0 || toY < 0 || toX > 103 || toY > 103) return 0;
    const int side = dx < 0 ? 0 : dy > 0 ? 1 : dx > 0 ? 2 : 3;  // a wall's angle: the side of its tile it is on
    const int64_t here = client.scene.getKey(client.user.plane, MapLocs::WALL, x, y), there = client.scene.getKey(client.user.plane, MapLocs::WALL, toX, toY);
    if (((int)here >> 20 & 3) == side && openOption(client, here) != -1) return here;
    if (((int)there >> 20 & 3) == ((side + 2) & 3) && openOption(client, there) != -1) return there;
    const int64_t scenery = client.scene.getKey(client.user.plane, MapLocs::SCENERY, toX, toY);
    return ((int)scenery >> 29 & 3) == 2 && openOption(client, scenery) != -1 ? scenery : 0;
}

// As choosing it from the menu does.
void open(Client& client, int64_t door) {
    static const int ACTIONS[] = {MenuActions::LOC_1, MenuActions::LOC_2, MenuActions::LOC_3, MenuActions::LOC_4, MenuActions::LOC_5};
    if (client.miniMenu.isOpen) return;
    MenuActions::run(client, MiniMenu::Entry("", "", ACTIONS[openOption(client, door)], door, (int)door & 0x7F, (int)door >> 7 & 0x7F));
    client.cross.type = 0;  // it would show where the mouse last clicked
}

} // namespace

PadWalk::PadWalk(Client& client) : client_(client), hidden(new Hidden()) {}
PadWalk::~PadWalk() = default;

void PadWalk::frame(double seconds) {
    Hidden& my = *hidden;
    const Gamepad::Stick s = Gamepad::leftStick();
    const double push = std::sqrt(s.x * s.x + s.y * s.y);
    const int fromX = client_.players.self->steps[0].x, fromY = client_.players.self->steps[0].y;
    if (fromX < 0 || fromY < 0 || fromX > 103 || fromY > 103) return;
    my.sinceSent += seconds;
    my.sinceStep += seconds;
    bool hasStepped = false;
    if (client_.camera.originX + fromX != my.lastX || client_.camera.originY + fromY != my.lastY) {
        // led by an action, or the server
        if (!my.walking && my.lastX != -1) client_.padTargets.facing(client_.camera.originX + fromX - my.lastX, client_.camera.originY + fromY - my.lastY);
        my.lastX = client_.camera.originX + fromX;
        my.lastY = client_.camera.originY + fromY;
        my.sinceStep = 0.0;
        my.stepped = hasStepped = true;
    }
    if (push < (my.walking ? WALK_UNTIL : WALK_FROM)) {
        // stops here, rather than walking on to where it was aimed; but a flick of the stick, over before the
        // server takes a step, is for one
        if (my.walking && (my.sentX != my.lastX || my.sentY != my.lastY)) {
            int x = fromX, y = fromY;
            if (!my.stepped) PadWalk::aim(client_.pathFinder.collisionMaps.at(client_.user.plane)->flags, std::cos(my.sentAngle), std::sin(my.sentAngle), 1, x, y);
            walkTo(client_, my, x, y);
        }
        my.walking = false;
        my.opened = 0;
        return;
    }
    double east, north;
    PadWalk::onMap(s.x, s.y, client_.camera.yaw, east, north);
    client_.padTargets.facing(east, north);
    const double angle = std::atan2(north, east);
    if (my.walking) {
        const double turned = std::fabs(std::remainder(angle - my.sentAngle, 2 * 3.14159265358979));
        const int left = std::max(std::abs(my.sentX - my.lastX), std::abs(my.sentY - my.lastY));
        if (!hasStepped && (my.sinceSent < SEND_EVERY || (turned < TURNED && left > 0 && my.sinceStep < STUCK_AFTER))) return;
    }
    int x = fromX, y = fromY;
    const int steps = client_.varps.activeVarps.at(RUN_VARP) == 1 ? RUNNING : WALKING;
    for (int i = 0; i < steps; i++) {  // each by itself, so that running leads the same way as walking
        PadWalk::aim(client_.pathFinder.collisionMaps.at(client_.user.plane)->flags, east, north, 1, x, y, [this](int tileX, int tileY, int dx, int dy) { return doorAt(client_, tileX, tileY, dx, dy) != 0; });
    }
    // on its way there already, or nowhere to go
    const bool same = my.walking && client_.camera.originX + x == my.sentX && client_.camera.originY + y == my.sentY;
    const bool blocked = x == fromX && y == fromY;
    if (blocked && my.walking && !same) walkTo(client_, my, x, y);
    if (!blocked && (!same || my.sinceStep >= STUCK_AFTER)) walkTo(client_, my, x, y);
    if (!my.walking) my.stepped = false;
    my.walking = true;
    my.sentAngle = angle;
    if (blocked) {
        my.sentX = my.lastX;
        my.sentY = my.lastY;
        my.sinceSent = 0.0;
        int dx, dy;
        const int64_t door = mainWay(east, north, dx, dy) ? doorAt(client_, fromX, fromY, dx, dy) : 0;
        if (door != 0 && door != my.opened) {
            my.opened = door;
            open(client_, door);
        }
    }
}

void PadWalk::stop() { Hidden& my = *hidden; my.walking = false; }

void PadWalk::onMap(double stickX, double stickY, double yaw, double& east, double& north) {
    const double angle = yaw * 3.14159265358979 / 1024.0;
    east = stickX * std::cos(angle) - stickY * std::sin(angle);
    north = stickX * std::sin(angle) + stickY * std::cos(angle);
}

void PadWalk::aim(const Grid<int>& flags, double east, double north, int steps, int& x, int& y,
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

} // namespace rt4
