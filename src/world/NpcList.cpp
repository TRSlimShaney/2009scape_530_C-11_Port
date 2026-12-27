#include "world/NpcList.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>

#include "config/NpcType.h"
#include "core/Random.h"
#include "world/CollisionMap.h"
#include "world/Npc.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {


NpcList::NpcList(Client& client) : client_(client) {}

void NpcList::clear() {
    size = 0;
    std::fill(npcs.begin(), npcs.end(), nullptr);
}

void NpcList::update() {
    for (int i = 0; i < size; i++) {
        const Ref<Npc> npc = npcs.at(ids[i]);
        if (npc != nullptr) npc->update(client_);
    }
}

namespace {

void wander(Client& client, Npc& npc) {
    CollisionMap& map = *client.pathFinder.collisionMaps.at(client.user.plane);
    const int size = npc.getSize(client);
    if ((npc.type->loginscreenproperties & 2) != 0 && npc.stepCount == 0 && randomDouble() * 1000.0 < 10.0) {
        const int dx = (int)std::floor(randomDouble() * 2.0 - 1.0 + 0.5), dy = (int)std::floor(randomDouble() * 2.0 - 1.0 + 0.5);
        if (dx != 0 || dy != 0) {
            const int fromX = npc.xFine >> 7, fromY = npc.yFine >> 7, x = fromX + dx, y = fromY + dy;
            npc.steps[0].x = x;
            npc.steps[0].y = y;
            npc.steps[0].speed = PathingEntity::WALK;
            map.setScenery(fromX, fromY, size, size, false, false);
            if (x >= 0 && x <= SceneGraph::SIZE - size && y >= 0 && y <= SceneGraph::SIZE - size && map.isClearLine(fromX, fromY, x, y)) {
                const int blocked = CollisionMap::UNKNOWN | CollisionMap::FLOOR | CollisionMap::GROUND_DECOR | CollisionMap::SCENERY | CollisionMap::ANY_WALL;
                for (int i = 0; size > 1 && i < size * size; i++) {
                    if ((map.flags.at(x + i / size, y + i % size) & blocked) != 0) return;
                }
                npc.stepCount = 1;
            }
        }
    }
    npc.walk(client);
    npc.turn(client);
    npc.animate(client);
    map.setScenery(npc.xFine >> 7, npc.yFine >> 7, size, size, false, true);
}

} // namespace

void NpcList::updateLoginScreen() {
    for (const Ref<Npc>& npc : npcs) {
        if (npc != nullptr) wander(client_, *npc);
    }
}

} // namespace rt4
