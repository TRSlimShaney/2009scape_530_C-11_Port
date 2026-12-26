#include "world/TilePick.h"

#include <algorithm>

#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Cheat.h"
#include "ui/Cross.h"
#include "ui/MouseWheel.h"
#include "ui/Selection.h"
#include "world/Camera.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

TilePick::Use s_use = TilePick::WALK;
bool s_isFound = false;
int s_tileX = 0, s_tileY = 0;

void act(int x, int y, TilePick::Use use) {
    const int worldX = Camera::originX + x, worldY = Camera::originY + y;
    Packet& out = *Protocol::outboundBuffer;
    if (Cheat::isTeleportKeyDown()) {
        Cheat::teleport(worldX, worldY, Player::plane);
        return;
    }
    switch (use) {
    case TilePick::WALK:
        if (!PathFinder::walkToOrNear(x, y, PathFinder::CLICK)) return;
        break;
    case TilePick::USE_SELECTION:
        out.p1isaac(ClientProt::USE_ON_TILE);
        out.mp4(Selection::componentId);
        out.p2add(worldX);
        out.ip2add(Selection::childId);
        out.p2add(worldY);
        break;
    case TilePick::FACE:
        out.p1isaac(ClientProt::CHOOSE_TILE);
        out.p2(worldY);
        out.p2(worldX);
        break;
    }
    Cross::show(Cross::WALK);
}

} // namespace

bool TilePick::isPending = false;
int TilePick::plane = 0, TilePick::x = 0, TilePick::y = 0;

void TilePick::start(int screenX, int screenY, Use use) {
    isPending = true;
    plane = Player::plane;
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
    if (MouseWheel::wheelRotation != 0 && Cheat::isTeleportKeyDown()) {
        const PathingEntity::Step& at = PlayerList::self->steps[0];
        Cheat::teleport(at.x + Camera::originX, at.y + Camera::originY, std::max(0, std::min(Player::plane - MouseWheel::wheelRotation, 3)));
    }
    if (!s_isFound) return;
    s_isFound = false;
    act(s_tileX, s_tileY, s_use);
}

} // namespace rt4
