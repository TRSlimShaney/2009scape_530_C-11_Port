#include "world/LocChanges.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "client/Client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/Object.h"
#include "graphics/SoftwareModel.h"
#include "world/LeaningModel.h"
#include "world/MapLocs.h"
#include "world/NearModels.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

const int SIZE = SceneGraph::SIZE;

// If its models are loaded; if not, they will be.
bool isReady(Client& client, const LocChanges::Look& look) {
    if (look.id < 0) return true;
    const int shape = look.shape == 11 ? 10 : look.shape >= 5 && look.shape <= 8 ? 4 : look.shape;
    return client.locTypes.get(look.id)->isReady(client, shape);
}

void show(Client& client, const LocChanges::Change& change, const LocChanges::Look& look) {
    MapLocs::replace(client, change.level, change.layer, change.x, change.y, look.id, look.shape, look.angle);
}

// True once there is nothing left to do.
bool updateOne(Client& client, LocChanges::Change& change) {
    if (change.end > 0) change.end--;
    if (change.end == 0) {
        if (!isReady(client, change.from)) return false;
        show(client, change, change.from);
        return true;
    }
    if (change.start > 0) change.start--;
    if (change.start != 0 || change.x < 1 || change.y < 1 || change.x > SIZE - 2 || change.y > SIZE - 2 || !isReady(client, change.to)) return false;
    show(client, change, change.to);
    change.start = -1;
    return change.from == change.to;
}

void attachNow(Client& client, const LocChanges::Attachment& from) {
    const Ref<PathingEntity> entity = from.entity < 0 ? Ref<PathingEntity>(client.players.withServerId(-from.entity - 1)) : Ref<PathingEntity>(client.npcs.npcs.at(from.entity - 1));
    if (entity == nullptr) return;
    const LocSite site(client, *client.locTypes.get(from.id), client.user.plane, from.x, from.y, from.angle);
    const int layer = MapLocs::layerOf(from.shape);
    client.nearModels.need(from.x, from.y);
    const Ref<Entity>* const found = client.scene.getEntity(client.user.plane, layer, from.x, from.y);
    if (found == nullptr || *found == nullptr) return;
    client.locChanges.set(client.user.plane, layer, from.x, from.y, {-1, 0, 0}, from.start + 1, from.end + 1);
    if (dynamic_cast<const LeaningModel*>(found->get()) != nullptr) return;  // only what decorates the ground
    PathingEntity::Attachment& to = entity->attachment;
    to.entity = *found;
    if (const SoftwareModel* const model = dynamic_cast<const SoftwareModel*>(found->get())) to.entity = model->unpacked();  // it is moved and joined
    to.start = client.cycle + from.start;
    to.end = client.cycle + from.end;
    to.xFine = site.fineX;
    to.yFine = site.fineY;
    to.height = site.height;
    to.fromX = from.x + std::min(from.fromX, from.toX);
    to.fromY = from.y + std::min(from.fromY, from.toY);
    to.toX = from.x + std::max(from.fromX, from.toX);
    to.toY = from.y + std::max(from.fromY, from.toY);
}

} // namespace

void LocChanges::Change::findOriginal(Client& client) {
    const int64_t key = client.scene.getKey(level, layer, x, y);
    from = {-1, 0, 0};
    if (key != 0) from = {(int)(key >> 32) & 0x7FFFFFFF, (int)key >> 14 & 31, (int)key >> 20 & 3};
}

void LocChanges::set(int level, int layer, int x, int y, const Look& look, int start, int end) {
    auto change = std::find_if(all.begin(), all.end(), [&](const Change& c) { return c.level == level && c.layer == layer && c.x == x && c.y == y; });
    if (change == all.end()) {
        Change made = {level, layer, x, y, look, look, start, end};
        made.findOriginal(client_);
        change = all.insert(all.end(), made);
    }
    change->to = look;
    change->start = start;
    change->end = end;
}

struct LocChanges::Hidden {
    std::vector<LocChanges::Attachment> attachments;  // new ones
};

namespace {

typedef LocChanges::Hidden Hidden;

} // namespace

LocChanges::LocChanges(Client& client) : client_(client), hidden(new Hidden()) {}
LocChanges::~LocChanges() = default;

void LocChanges::attach(const Attachment& attachment) { Hidden& my = *hidden; my.attachments.push_back(attachment); }

void LocChanges::update() {
    Hidden& my = *hidden;
    for (size_t i = 0; i < all.size();) {
        if (updateOne(client_, all[i])) all.erase(all.begin() + i);
        else i++;
    }
    while (!my.attachments.empty()) {
        const Attachment next = my.attachments.front();
        my.attachments.erase(my.attachments.begin());
        attachNow(client_, next);
    }
}

void LocChanges::undo(int level, int x, int y, int size) {
    for (Change& change : all) {
        if (change.level == level && change.x >= x && change.x < x + size && change.y >= y && change.y < y + size) change.end = 0;
    }
}

void LocChanges::shift(int x, int y) {
    for (Change& change : all) {
        change.x += x;
        change.y += y;
    }
    all.erase(std::remove_if(all.begin(), all.end(), [](const Change& c) { return c.x < 0 || c.y < 0 || c.x >= SIZE || c.y >= SIZE; }), all.end());
}

void LocChanges::redo() {
    all.erase(std::remove_if(all.begin(), all.end(), [](const Change& c) { return c.end != -1; }), all.end());
    for (Change& change : all) {
        change.start = 0;
        change.findOriginal(client_);
    }
}

void LocChanges::clear() { all.clear(); }

} // namespace rt4
