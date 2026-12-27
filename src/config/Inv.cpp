#include "config/Inv.h"

#include "client/Client.h"
#include <algorithm>
#include <unordered_map>
#include <vector>

#include "config/InvType.h"
#include "config/InvTypeList.h"
#include "core/Arithmetic.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"

namespace rt4 {

namespace {

struct Slot {
    int obj, count;
};
const Slot NOTHING = {-1, 0};

} // namespace

struct Inv::Hidden {
    std::unordered_map<int, std::vector<Slot>> containers;
};

namespace {

typedef Inv::Hidden Hidden;

// No places for one that isn't known
const std::vector<Slot>& slotsOf(Hidden& my, int inv) {
    static const std::vector<Slot> NONE;
    const auto found = my.containers.find(inv);
    return found == my.containers.end() ? NONE : found->second;
}

const Slot& at(Hidden& my, int inv, int slot) {
    const std::vector<Slot>& slots = slotsOf(my, inv);
    return slot >= 0 && slot < (int)slots.size() ? slots[(size_t)slot] : NOTHING;
}

} // namespace

Inv::Inv(Client& client) : client_(client), hidden(new Hidden()) {}
Inv::~Inv() = default;

void Inv::set(int inv, int slot, int obj, int count) {
    Hidden& my = *hidden;
    std::vector<Slot>& slots = my.containers[inv];
    if (slot >= (int)slots.size()) slots.resize((size_t)slot + 1, NOTHING);
    slots[(size_t)slot] = Slot{obj, count};
}

void Inv::empty(int inv) {
    Hidden& my = *hidden;
    const auto found = my.containers.find(inv);
    if (found != my.containers.end()) std::fill(found->second.begin(), found->second.end(), NOTHING);
}

void Inv::remove(int inv) { Hidden& my = *hidden; my.containers.erase(inv); }
void Inv::clear() { Hidden& my = *hidden; my.containers.clear(); }

int Inv::getItemType(int inv, int slot) { Hidden& my = *hidden; return at(my, inv, slot).obj; }
int Inv::getItemCount(int inv, int slot) { Hidden& my = *hidden; return at(my, inv, slot).count; }

int Inv::getSlotTotal(int inv, int obj) {
    Hidden& my = *hidden;
    Wrapping total;
    for (const Slot& slot : slotsOf(my, inv)) {
        if (obj != -1 && slot.obj == obj) total += slot.count;
    }
    return total;
}

int Inv::getFreeSpace(int inv) {
    Hidden& my = *hidden;
    if (inv < 0) return 0;
    int used = 0;
    for (const Slot& slot : slotsOf(my, inv)) used += slot.obj != -1;
    return client_.invTypes.get(inv)->size - used;
}

int Inv::getTotalParam(bool multiplyByStack, int inv, int param) {
    Hidden& my = *hidden;
    Wrapping total;
    for (const Slot& slot : slotsOf(my, inv)) {
        if (slot.obj < 0 || slot.obj >= client_.objTypes.capacity) continue;
        total += client_.objTypes.get(slot.obj)->params.getInt(param, 0) * Wrapping(multiplyByStack ? slot.count : 1);
    }
    return total;
}

} // namespace rt4
