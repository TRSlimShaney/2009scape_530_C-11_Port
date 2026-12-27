#include "world/TilePick.h"

#include "client/Client.h"
#include <algorithm>

#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Cheat.h"
#include "ui/Cross.h"
#include "ui/Mouse.h"
#include "ui/Selection.h"
#include "world/Camera.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {

namespace {

TilePick::Use s_use = TilePick::WALK;
bool s_isFound = false;
int s_tileX = 0, s_tileY = 0;

void act(int x, int y, TilePick::Use use) {
    const int worldX = theClient().camera.originX + x, worldY = theClient().camera.originY + y;
    Packet& out = theClient().protocol.outboundBuffer;
    if (theClient().cheats.isTeleportKeyDown()) {
        theClient().cheats.teleport(worldX, worldY, theClient().user.plane);
        return;
    }
    switch (use) {
    case TilePick::WALK:
        if (!theClient().pathFinder.walkToOrNear(x, y, PathFinder::CLICK)) return;
        break;
    case TilePick::USE_SELECTION:
        out.p1isaac(ClientProt::USE_ON_TILE);
        out.mp4(theClient().selection.componentId);
        out.p2add(worldX);
        out.ip2add(theClient().selection.childId);
        out.p2add(worldY);
        break;
    case TilePick::FACE:
        out.p1isaac(ClientProt::CHOOSE_TILE);
        out.p2(worldY);
        out.p2(worldX);
        break;
    }
    theClient().cross.show(Cross::WALK);
}

} // namespace


void TilePick::start(int screenX, int screenY, Use use) {
    isPending = true;
    plane = theClient().user.plane;
    x = screenX;
    y = screenY;
    s_use = use;
    s_isFound = false;
}

void TilePick::found(int tileX, int tileY) {
    s_isFound = true;
    s_tileX = tileX;
    s_tileY = tileY;
}

void TilePick::stop() { isPending = false; }

void TilePick::update() {
    // Staff go up and down with the wheel.
    if (theClient().mouse.wheelRotation != 0 && theClient().cheats.isTeleportKeyDown()) {
        const PathingEntity::Step& at = theClient().players.self->steps[0];
        theClient().cheats.teleport(at.x + theClient().camera.originX, at.y + theClient().camera.originY, std::max(0, std::min(theClient().user.plane - theClient().mouse.wheelRotation, 3)));
    }
    if (!s_isFound) return;
    s_isFound = false;
    act(s_tileX, s_tileY, s_use);
}

} // namespace rt4
