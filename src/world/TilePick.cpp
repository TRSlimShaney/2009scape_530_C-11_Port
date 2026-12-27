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

struct TilePick::Hidden {
    TilePick::Use use = TilePick::WALK;
    bool isFound = false;
    int tileX = 0, tileY = 0;
};

namespace {

typedef TilePick::Hidden Hidden;

} // namespace

TilePick::TilePick() : hidden(new Hidden()) {}
TilePick::~TilePick() = default;

void TilePick::start(int screenX, int screenY, Use use) {
    Hidden& my = *hidden;
    isPending = true;
    plane = theClient().user.plane;
    x = screenX;
    y = screenY;
    my.use = use;
    my.isFound = false;
}

void TilePick::found(int tileX, int tileY) {
    Hidden& my = *hidden;
    my.isFound = true;
    my.tileX = tileX;
    my.tileY = tileY;
}

void TilePick::stop() { isPending = false; }

void TilePick::update() {
    Hidden& my = *hidden;
    // Staff go up and down with the wheel.
    if (theClient().mouse.wheelRotation != 0 && theClient().cheats.isTeleportKeyDown()) {
        const PathingEntity::Step& at = theClient().players.self->steps[0];
        theClient().cheats.teleport(at.x + theClient().camera.originX, at.y + theClient().camera.originY, std::max(0, std::min(theClient().user.plane - theClient().mouse.wheelRotation, 3)));
    }
    if (!my.isFound) return;
    my.isFound = false;
    act(my.tileX, my.tileY, my.use);
}

} // namespace rt4
