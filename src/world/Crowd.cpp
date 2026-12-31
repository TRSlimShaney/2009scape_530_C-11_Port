#include "world/Crowd.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>

#include "client/Client.h"
#include "config/BasType.h"
#include "config/NpcType.h"
#include "core/Object.h"
#include "ui/MiniMap.h"
#include "world/Npc.h"
#include "world/NpcLimit.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerLimit.h"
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

    Tiles(Client& client, const PathingEntity& entity) {
        const int size = entity.getSize(client), x = (entity.xFine - size * 64) >> 7, y = (entity.yFine - size * 64) >> 7;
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
bool isStanding(Client& client, const PathingEntity& entity) {
    const int middle = (entity.getSize(client) & 1) * 64;
    return (entity.xFine & 127) == middle && (entity.yFine & 127) == middle;
}

void count(Client& client, Counts& counts, const PathingEntity& entity) {
    if (isStanding(client, entity)) Tiles(client, entity).add(counts, 1);
}

// There are others, that come later, on all its tiles.
bool isHidden(Client& client, Counts& counts, const PathingEntity& entity) {
    if (!isStanding(client, entity)) return false;
    const Tiles tiles(client, entity);
    if (!tiles.areAllShared(counts)) return false;
    tiles.add(counts, -1);
    return true;
}

void add(Client& client, Counts& counts, const Ref<Player>& player, int64_t key) {
    player->lowDetail = false;
    if (key != SELF_KEY && client.players.size > 50) player->lowDetail = player->movement.id == player->getBasType(client)->idle;
    // The original never hides players of three tiles and the like, by mistake.
    const int size = player->getSize(client);
    if ((size == 1 || (size & 1) == 0) && isHidden(client, counts, *player)) return;
    player->tileHeight = client.scene.getTileHeight(client.user.plane, player->xFine, player->yFine);
    const PathingEntity::Attachment& attachment = player->attachment;
    if (attachment.entity == nullptr || client.cycle < attachment.start || client.cycle >= attachment.end) {
        client.scene.addMoving(client.user.plane, player->xFine, player->yFine, player->tileHeight, (size - 1) * 64 + 60, player, player->currentAngle, key, player->stretches);
        return;
    }
    player->lowDetail = false;
    client.scene.addMovingOn(client.user.plane, player->xFine, player->yFine, player->tileHeight, player, player->currentAngle, key, attachment.fromX, attachment.fromY, attachment.toX, attachment.toY);
}

} // namespace

struct Crowd::Hidden {
    Counts counts;
};

Crowd::Crowd(Client& client) : client_(client), hidden(new Hidden()) {}
Crowd::~Crowd() = default;

void Crowd::begin() {
    std::memset(hidden->counts, 0, sizeof hidden->counts);
    client_.npcLimit.choose();  // not in the original
}

void Crowd::addSelf() {
    const Ref<Player>& self = client_.players.self;
    if (client_.miniMap.flagX == self->xFine >> 7 && client_.miniMap.flagY == self->yFine >> 7) client_.miniMap.flagX = 0;
    if (!self->isVisible()) return;
    count(client_, hidden->counts, *self);
    add(client_, hidden->counts, self, SELF_KEY);
}

void Crowd::addPlayers() {
    client_.playerLimit.choose();  // not in the original
    const auto forEach = [this](const std::function<void(Counts&, const Ref<Player>&, int64_t)>& act) {
        for (int i = 0; i < client_.players.size; i++) {
            const int id = client_.players.ids[i];
            const Ref<Player> player = client_.players.players.at(id);
            if (player != nullptr && player->isVisible() && !player->isLeftOut && !player->isUnder) act(hidden->counts, player, (int64_t)id << 32);
        }
    };
    forEach([this](Counts& counts, const Ref<Player>& player, int64_t) { count(client_, counts, *player); });
    forEach([this](Counts& counts, const Ref<Player>& player, int64_t key) { add(client_, counts, player, key); });
}

void Crowd::addNpcs(bool withPriority) {
    const auto isShown = [withPriority, this](const Ref<Npc>& npc) {
        return npc != nullptr && npc->isVisible() && !npc->isLeftOut && npc->type->toprenderpriority == withPriority && npc->type->isThere(client_);
    };
    for (int i = 0; i < client_.npcs.size; i++) {
        const Ref<Npc>& npc = client_.npcs.npcs.at(client_.npcs.ids[i]);
        if (isShown(npc)) count(client_, hidden->counts, *npc);
    }
    for (int i = 0; i < client_.npcs.size; i++) {
        const int id = client_.npcs.ids[i];
        const Ref<Npc>& npc = client_.npcs.npcs.at(id);
        if (!isShown(npc) || isHidden(client_, hidden->counts, *npc)) continue;
        int64_t key = (int64_t)id << 32 | 0x20000000;
        if (!npc->type->interactive) key |= INT64_MIN;
        npc->tileHeight = client_.scene.getTileHeight(client_.user.plane, npc->xFine, npc->yFine);
        client_.scene.addMoving(client_.user.plane, npc->xFine, npc->yFine, npc->tileHeight, npc->getSize(client_) * 64 - 4, npc, npc->currentAngle, key, npc->stretches);
    }
}

} // namespace rt4
