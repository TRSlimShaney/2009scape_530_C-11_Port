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

void act(Client& client, int x, int y, TilePick::Use use) {
    const int worldX = client.camera.originX + x, worldY = client.camera.originY + y;
    Packet& out = client.protocol.outboundBuffer;
    if (client.cheats.isTeleportKeyDown()) {
        client.cheats.teleport(worldX, worldY, client.user.plane);
        return;
    }
    switch (use) {
    case TilePick::WALK:
        if (!client.pathFinder.walkToOrNear(x, y, PathFinder::CLICK)) return;
        break;
    case TilePick::USE_SELECTION:
        out.p1isaac(ClientProt::USE_ON_TILE);
        out.mp4(client.selection.componentId);
        out.p2add(worldX);
        out.ip2add(client.selection.childId);
        out.p2add(worldY);
        break;
    case TilePick::FACE:
        out.p1isaac(ClientProt::CHOOSE_TILE);
        out.p2(worldY);
        out.p2(worldX);
        break;
    }
    client.cross.show(Cross::WALK);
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

TilePick::TilePick(Client& client) : client_(client), hidden(new Hidden()) {}
TilePick::~TilePick() = default;

void TilePick::start(int screenX, int screenY, Use use) {
    Hidden& my = *hidden;
    isPending = true;
    plane = client_.user.plane;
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
    if (client_.mouse.wheelRotation != 0 && client_.cheats.isTeleportKeyDown()) {
        const PathingEntity::Step& at = client_.players.self->steps[0];
        client_.cheats.teleport(at.x + client_.camera.originX, at.y + client_.camera.originY, std::max(0, std::min(client_.user.plane - client_.mouse.wheelRotation, 3)));
    }
    if (!my.isFound) return;
    my.isFound = false;
    act(client_, my.tileX, my.tileY, my.use);
}

} // namespace rt4
