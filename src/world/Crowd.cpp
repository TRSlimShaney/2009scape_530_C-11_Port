#include "world/Crowd.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "client/Client.h"
#include "config/BasType.h"
#include "config/NpcType.h"
#include "core/Object.h"
#include "ui/MiniMap.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

const int SIZE = SceneGraph::SIZE;
const int64_t SELF_KEY = (int64_t)2047 << 32;

typedef int Counts[SIZE][SIZE];  // of those standing on each tile

struct Tiles {
    int fromX, fromY, toX, toY;

    explicit Tiles(const PathingEntity& entity) {
        const int size = entity.getSize(), x = (entity.xFine - size * 64) >> 7, y = (entity.yFine - size * 64) >> 7;
        fromX = std::max(x, 0);
        fromY = std::max(y, 0);
        toX = std::min(x + size, SIZE);
        toY = std::min(y + size, SIZE);
    }
    void add(Counts& counts, int count) const {
        for (int x = fromX; x < toX; x++) {
            for (int y = fromY; y < toY; y++) counts[x][y] += count;
        }
    }
    bool areAllShared(const Counts& counts) const {
        for (int x = fromX; x < toX; x++) {
            for (int y = fromY; y < toY; y++) {
                if (counts[x][y] <= 1) return false;
            }
        }
        return true;
    }
};

// Not on its way between tiles
bool isStanding(const PathingEntity& entity) {
    const int middle = (entity.getSize() & 1) * 64;
    return (entity.xFine & 127) == middle && (entity.yFine & 127) == middle;
}

void count(Counts& counts, const PathingEntity& entity) {
    if (isStanding(entity)) Tiles(entity).add(counts, 1);
}

// There are others, that come later, on all its tiles.
bool isHidden(Counts& counts, const PathingEntity& entity) {
    if (!isStanding(entity)) return false;
    const Tiles tiles(entity);
    if (!tiles.areAllShared(counts)) return false;
    tiles.add(counts, -1);
    return true;
}

void add(Counts& counts, const Ref<Player>& player, int64_t key) {
    player->lowDetail = false;
    if (key != SELF_KEY && theClient().players.size > 50) player->lowDetail = player->movement.id == player->getBasType()->idle;
    // The original never hides players of three tiles and the like, by mistake.
    const int size = player->getSize();
    if ((size == 1 || (size & 1) == 0) && isHidden(counts, *player)) return;
    player->tileHeight = theClient().scene.getTileHeight(theClient().user.plane, player->xFine, player->yFine);
    const PathingEntity::Attachment& attachment = player->attachment;
    if (attachment.entity == nullptr || theClient().cycle < attachment.start || theClient().cycle >= attachment.end) {
        theClient().scene.addMoving(theClient().user.plane, player->xFine, player->yFine, player->tileHeight, (size - 1) * 64 + 60, player, player->currentAngle, key, player->stretches);
        return;
    }
    player->lowDetail = false;
    theClient().scene.addMovingOn(theClient().user.plane, player->xFine, player->yFine, player->tileHeight, player, player->currentAngle, key, attachment.fromX, attachment.fromY, attachment.toX, attachment.toY);
}

} // namespace

struct Crowd::Hidden {
    Counts counts;
};

Crowd::Crowd() : hidden(new Hidden()) {}
Crowd::~Crowd() = default;

void Crowd::begin() { std::memset(hidden->counts, 0, sizeof hidden->counts); }

void Crowd::addSelf() {
    const Ref<Player>& self = theClient().players.self;
    if (theClient().miniMap.flagX == self->xFine >> 7 && theClient().miniMap.flagY == self->yFine >> 7) theClient().miniMap.flagX = 0;
    if (!self->isVisible()) return;
    count(hidden->counts, *self);
    add(hidden->counts, self, SELF_KEY);
}

void Crowd::addPlayers() {
    const auto forEach = [this](void (*act)(Counts&, const Ref<Player>&, int64_t)) {
        for (int i = 0; i < theClient().players.size; i++) {
            const int id = theClient().players.ids[i];
            const Ref<Player> player = theClient().players.players.at(id);
            if (player != nullptr && player->isVisible()) act(hidden->counts, player, (int64_t)id << 32);
        }
    };
    forEach([](Counts& counts, const Ref<Player>& player, int64_t) { count(counts, *player); });
    forEach(add);
}

void Crowd::addNpcs(bool withPriority) {
    const auto isShown = [withPriority](const Ref<Npc>& npc) {
        return npc != nullptr && npc->isVisible() && npc->type->toprenderpriority == withPriority && npc->type->isThere();
    };
    for (int i = 0; i < theClient().npcs.size; i++) {
        const Ref<Npc>& npc = theClient().npcs.npcs.at(theClient().npcs.ids[i]);
        if (isShown(npc)) count(hidden->counts, *npc);
    }
    for (int i = 0; i < theClient().npcs.size; i++) {
        const int id = theClient().npcs.ids[i];
        const Ref<Npc>& npc = theClient().npcs.npcs.at(id);
        if (!isShown(npc) || isHidden(hidden->counts, *npc)) continue;
        int64_t key = (int64_t)id << 32 | 0x20000000;
        if (!npc->type->interactive) key |= INT64_MIN;
        npc->tileHeight = theClient().scene.getTileHeight(theClient().user.plane, npc->xFine, npc->yFine);
        theClient().scene.addMoving(theClient().user.plane, npc->xFine, npc->yFine, npc->tileHeight, npc->getSize() * 64 - 4, npc, npc->currentAngle, key, npc->stretches);
    }
}

} // namespace rt4
