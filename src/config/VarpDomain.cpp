#include "config/VarpDomain.h"

#include "client/Client.h"
#include <cstdint>
#include <map>

#include "audio/AreaSoundManager.h"
#include "config/VarbitType.h"
#include "config/VarbitTypeList.h"
#include "config/VarpType.h"
#include "config/VarpTypeList.h"
#include "core/UniqueArray.h"
#include "core/MonotonicClock.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

const int DELAY = 500;  // milliseconds

struct Pending {
    int64_t time;       // when to act on it
    bool isFromServer;  // take the server's value over; otherwise the client's change just stands
};

int maskOf(const VarbitType& type) {
    return (int)((2u << (type.endBit - type.startBit)) - 1);
}

// The variable's value with those bits of it set to the given one, or to 0 if that doesn't fit.
int withVarbit(int varp, const VarbitType& type, int value) {
    const int mask = maskOf(type);
    if (value < 0 || value > mask) value = 0;
    return (varp & ~(int)((uint32_t)mask << type.startBit)) | (int)((uint32_t)value << type.startBit);
}

} // namespace

struct VarpDomain::Hidden {
    std::map<int, Pending> pending;
};

namespace {

typedef VarpDomain::Hidden Hidden;

} // namespace

VarpDomain::VarpDomain() : hidden(new Hidden()) {}
VarpDomain::~VarpDomain() = default;

void VarpDomain::reset() {
    Hidden& my = *hidden;
    for (int i = 0; i < theClient().varpTypes.count; i++) {
        if (theClient().varpTypes.get(i)->clientCode == 0) {
            varp.at(i) = 0;
            activeVarps.at(i) = 0;
        }
    }
    my.pending.clear();
}

void VarpDomain::set(int value, int id) {
    Hidden& my = *hidden;
    if (id >= varp.length()) return;
    varp.at(id) = value;
    const auto pending = my.pending.find(id);
    if (pending == my.pending.end()) {
        my.pending[id] = Pending{0, true};
    } else if (pending->second.time != 0) {
        pending->second = Pending{MonotonicClock::currentTimeMillis() + DELAY, true};
    }
}

void VarpDomain::setVarp(int id, int value) {
    Hidden& my = *hidden;
    activeVarps.at(id) = value;
    my.pending[id] = Pending{MonotonicClock::currentTimeMillis() + DELAY, false};
}

int VarpDomain::getVarbit(int id) {
    const Ref<VarbitType> type = theClient().varbitTypes.get(id);
    return (activeVarps.at(type->baseVar) >> type->startBit) & maskOf(*type);
}

void VarpDomain::setVarbitClient(int id, int value) {
    const Ref<VarbitType> type = theClient().varbitTypes.get(id);
    setVarp(type->baseVar, withVarbit(activeVarps.at(type->baseVar), *type, value));
}

void VarpDomain::setVarbit(int value, int id) {
    const Ref<VarbitType> type = theClient().varbitTypes.get(id);
    set(withVarbit(varp.at(type->baseVar), *type, value), type->baseVar);
}

void VarpDomain::update() {
    Hidden& my = *hidden;
    const int64_t now = MonotonicClock::currentTimeMillis();
    for (auto pending = my.pending.begin(); pending != my.pending.end();) {
        if (pending->second.time >= now) {
            ++pending;
            continue;
        }
        const int id = pending->first;
        const bool isFromServer = pending->second.isFromServer;
        pending = my.pending.erase(pending);
        if (isFromServer) {
            activeVarps.at(id) = varp.at(id);
            refreshMagicVarp(id);
            updates.add(id);
        }
    }
}

void VarpDomain::restoreAll() {
    for (int id = 0; id < COUNT; id++) {
        if (varp.at(id) == activeVarps.at(id)) continue;
        activeVarps.at(id) = varp.at(id);
        refreshMagicVarp(id);
        updates.add(id);
    }
}

void VarpDomain::refreshMagicVarp(int id) {
    theClient().interfaces.redrawOlder();
    theClient().areaSounds.updateMulti();
    const int value = activeVarps.at(id);
    switch (theClient().varpTypes.get(id)->clientCode) {
        case 5: mouseButtons = value; break;
        case 6: chatEffectsDisabled = value; break;
        case 9: inserting = value; break;
        default: break;
    }
}

} // namespace rt4
