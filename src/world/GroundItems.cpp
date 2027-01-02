#include "world/GroundItems.h"

#include "client/Client.h"
#include <algorithm>
#include <bitset>
#include <cstdint>
#include <unordered_map>
#include <utility>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "core/Object.h"
#include "graphics/Model.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

void GroundItem::render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) {
    const Ref<Model> model = client.objTypes.get(obj)->getModel(client, -1, 0, nullptr, amount, 0);
    if (model == nullptr) return;
    model->render(client, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, level);
    minY_ = model->getMinY();
}

namespace {

const int SIZE = SceneGraph::SIZE;

} // namespace

// Not in the original, which has a list for each tile
struct GroundItems::Hidden {
    std::unordered_map<int, GroundItems::Items> items;  // by keyOf; only where there are some
    std::bitset<4 * SIZE * SIZE> may;  // without a bit there are none: a whole area is asked for in each frame
};

namespace {

typedef GroundItems::Hidden Hidden;

int keyOf(int level, int x, int y) { return (level * SIZE + x) * SIZE + y; }

// Null where there are none
GroundItems::Items* here(Client& client, Hidden& my, int x, int y) {
    const auto found = my.items.find(keyOf(client.user.plane, x, y));
    return found == my.items.end() ? nullptr : &found->second;
}

bool isOnMap(int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE; }

} // namespace

GroundItems::GroundItems(Client& client) : client_(client), hidden(new Hidden()) {}
GroundItems::~GroundItems() = default;

const GroundItems::Items& GroundItems::at(int level, int x, int y) {
    static const Items NONE;
    Hidden& my = *hidden;
    const int key = keyOf(level, x, y);
    if (!my.may[(size_t)key]) return NONE;
    const auto found = my.items.find(key);
    return found == my.items.end() ? NONE : found->second;
}

void GroundItems::add(int x, int y, int obj, int amount) {
    Hidden& my = *hidden;
    if (!isOnMap(x, y)) return;
    const int key = keyOf(client_.user.plane, x, y);
    my.items[key].push_back(makeRef<GroundItem>(obj, amount));
    my.may.set((size_t)key);
    show(x, y);
}

void GroundItems::setAmount(int x, int y, int obj, int from, int to) {
    if (!isOnMap(x, y)) return;
    for (const Ref<GroundItem>& item : at(client_.user.plane, x, y)) {
        if (item->obj != obj || item->amount != from) continue;
        item->amount = to;
        break;
    }
    show(x, y);
}

void GroundItems::remove(int x, int y, int obj) {
    Hidden& my = *hidden;
    if (!isOnMap(x, y)) return;
    if (Items* const items = here(client_, my, x, y)) {
        const auto found = std::find_if(items->begin(), items->end(), [obj](const Ref<GroundItem>& item) { return item->obj == obj; });
        if (found != items->end()) items->erase(found);
        if (items->empty()) my.items.erase(keyOf(client_.user.plane, x, y));
    }
    show(x, y);
}

void GroundItems::clear(int x, int y) {
    Hidden& my = *hidden;
    if (!isOnMap(x, y) || my.items.erase(keyOf(client_.user.plane, x, y)) == 0) return;
    show(x, y);
}

void GroundItems::clear() {
    Hidden& my = *hidden;
    my.items.clear();
    my.may.reset();
}

void GroundItems::shift(int x, int y) {
    Hidden& my = *hidden;
    std::unordered_map<int, Items> moved;
    for (auto& entry : my.items) {
        const int level = entry.first / (SIZE * SIZE), toX = entry.first / SIZE % SIZE + x, toY = entry.first % SIZE + y;
        if (isOnMap(toX, toY)) moved[keyOf(level, toX, toY)] = std::move(entry.second);
    }
    my.items.swap(moved);
    my.may.reset();
    for (const auto& entry : my.items) my.may.set((size_t)entry.first);
}

void GroundItems::show(int x, int y) {
    Hidden& my = *hidden;
    Items* const some = here(client_, my, x, y);
    if (some == nullptr) {
        client_.scene.removeObjStack(client_.user.plane, x, y);
        return;
    }
    Items& items = *some;
    auto best = items.end();
    int bestValue = -99999999;
    for (auto item = items.begin(); item != items.end(); ++item) {
        const Ref<ObjType> type = client_.objTypes.get((*item)->obj);
        const int value = type->cost * (type->stackable == 1 ? (*item)->amount + 1 : 1);
        if (value <= bestValue) continue;
        bestValue = value;
        best = item;
    }
    if (best == items.end()) {
        client_.scene.removeObjStack(client_.user.plane, x, y);
        return;
    }
    std::rotate(items.begin(), best, best + 1);
    // Two others of different kinds are seen below it.
    const Ref<GroundItem>& first = items[0];
    Ref<GroundItem> second, third;
    for (const Ref<GroundItem>& item : items) {
        if (item->obj == first->obj) continue;
        if (second == nullptr) second = item;
        else if (third == nullptr && item->obj != second->obj) third = item;
    }
    const int height = client_.scene.getTileHeight(client_.user.plane, x * 128 + 64, y * 128 + 64);
    client_.scene.setObjStack(client_.user.plane, x, y, height, first, 3 << 29 | y << 7 | x, second, third);
}

} // namespace rt4
