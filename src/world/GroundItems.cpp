#include "world/GroundItems.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <utility>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "core/Object.h"
#include "graphics/Model.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

void GroundItem::render(int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) {
    const Ref<Model> model = theClient().objTypes.get(obj)->getModel(-1, 0, nullptr, amount, 0);
    if (model == nullptr) return;
    model->render(yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, level);
    minY_ = model->getMinY();
}

namespace {

const int SIZE = SceneGraph::SIZE;
GroundItems::Items s_items[4][SIZE][SIZE];

GroundItems::Items& here(int x, int y) { return s_items[theClient().user.plane][x][y]; }

bool isOnMap(int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE; }

} // namespace

const GroundItems::Items& GroundItems::at(int level, int x, int y) { return s_items[level][x][y]; }

void GroundItems::add(int x, int y, int obj, int amount) {
    if (!isOnMap(x, y)) return;
    here(x, y).push_back(makeRef<GroundItem>(obj, amount));
    show(x, y);
}

void GroundItems::setAmount(int x, int y, int obj, int from, int to) {
    if (!isOnMap(x, y)) return;
    for (const Ref<GroundItem>& item : here(x, y)) {
        if (item->obj != obj || item->amount != from) continue;
        item->amount = to;
        break;
    }
    show(x, y);
}

void GroundItems::remove(int x, int y, int obj) {
    if (!isOnMap(x, y)) return;
    Items& items = here(x, y);
    const auto found = std::find_if(items.begin(), items.end(), [obj](const Ref<GroundItem>& item) { return item->obj == obj; });
    if (found != items.end()) items.erase(found);
    show(x, y);
}

void GroundItems::clear(int x, int y) {
    if (!isOnMap(x, y) || here(x, y).empty()) return;
    here(x, y).clear();
    show(x, y);
}

void GroundItems::clear() {
    for (auto& level : s_items) {
        for (auto& column : level) {
            for (Items& items : column) items.clear();
        }
    }
}

void GroundItems::shift(int x, int y) {
    // In an order in which none is overwritten before it is moved
    for (auto& level : s_items) {
        for (int i = 0; i < SIZE; i++) {
            const int toX = x > 0 ? SIZE - 1 - i : i;
            for (int j = 0; j < SIZE; j++) {
                const int toY = y > 0 ? SIZE - 1 - j : j;
                if (x == 0 && y == 0) return;
                if (isOnMap(toX - x, toY - y)) level[toX][toY] = std::move(level[toX - x][toY - y]);
                else level[toX][toY].clear();
            }
        }
    }
}

void GroundItems::show(int x, int y) {
    Items& items = here(x, y);
    auto best = items.end();
    int bestValue = -99999999;
    for (auto item = items.begin(); item != items.end(); ++item) {
        const Ref<ObjType> type = theClient().objTypes.get((*item)->obj);
        const int value = type->cost * (type->stackable == 1 ? (*item)->amount + 1 : 1);
        if (value <= bestValue) continue;
        bestValue = value;
        best = item;
    }
    if (best == items.end()) {
        theClient().scene.removeObjStack(theClient().user.plane, x, y);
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
    const int height = theClient().scene.getTileHeight(theClient().user.plane, x * 128 + 64, y * 128 + 64);
    theClient().scene.setObjStack(theClient().user.plane, x, y, height, first, 3 << 29 | y << 7 | x, second, third);
}

} // namespace rt4
