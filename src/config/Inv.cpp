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

std::unordered_map<int, std::vector<Slot>> s_containers;

// No places for one that isn't known
const std::vector<Slot>& slotsOf(int inv) {
    static const std::vector<Slot> NONE;
    const auto found = s_containers.find(inv);
    return found == s_containers.end() ? NONE : found->second;
}

const Slot& at(int inv, int slot) {
    const std::vector<Slot>& slots = slotsOf(inv);
    return slot >= 0 && slot < (int)slots.size() ? slots[(size_t)slot] : NOTHING;
}

} // namespace

void Inv::set(int inv, int slot, int obj, int count) {
    std::vector<Slot>& slots = s_containers[inv];
    if (slot >= (int)slots.size()) slots.resize((size_t)slot + 1, NOTHING);
    slots[(size_t)slot] = Slot{obj, count};
}

void Inv::empty(int inv) {
    const auto found = s_containers.find(inv);
    if (found != s_containers.end()) std::fill(found->second.begin(), found->second.end(), NOTHING);
}

void Inv::remove(int inv) { s_containers.erase(inv); }
void Inv::clear() { s_containers.clear(); }

int Inv::getItemType(int inv, int slot) { return at(inv, slot).obj; }
int Inv::getItemCount(int inv, int slot) { return at(inv, slot).count; }

int Inv::getSlotTotal(int inv, int obj) {
    Wrapping total;
    for (const Slot& slot : slotsOf(inv)) {
        if (obj != -1 && slot.obj == obj) total += slot.count;
    }
    return total;
}

int Inv::getFreeSpace(int inv) {
    if (inv < 0) return 0;
    int used = 0;
    for (const Slot& slot : slotsOf(inv)) used += slot.obj != -1;
    return theClient().invTypes.get(inv)->size - used;
}

int Inv::getTotalParam(bool multiplyByStack, int inv, int param) {
    Wrapping total;
    for (const Slot& slot : slotsOf(inv)) {
        if (slot.obj < 0 || slot.obj >= theClient().objTypes.capacity) continue;
        total += theClient().objTypes.get(slot.obj)->params.getInt(param, 0) * Wrapping(multiplyByStack ? slot.count : 1);
    }
    return total;
}

} // namespace rt4
