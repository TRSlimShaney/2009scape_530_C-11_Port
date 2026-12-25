#include "config/VarpDomain.h"

#include "audio/AreaSoundManager.h"
#include "config/VarbitType.h"
#include "config/VarbitTypeList.h"
#include "config/VarpType.h"
#include "config/VarpTypeList.h"
#include "core/HashTable.h"
#include "core/JagString.h"
#include "core/LongNode.h"
#include "core/MonotonicClock.h"
#include "core/Node.h"
#include "ui/InterfaceList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> VarpDomain::updatedVarps;
JArray<int> VarpDomain::varp;
JArray<int> VarpDomain::activeVarps;
Ref<JagString> VarpDomain::NULL_STRING;
JArray<int> VarpDomain::BIT_MASKS;
int VarpDomain::updatedVarpsWriterIndex = 0;
Ref<HashTable> VarpDomain::pendingVarpTimers;
int VarpDomain::chatEffectsDisabled = 0;
int VarpDomain::mouseButtons = 0;
int VarpDomain::inserting = 0;

void VarpDomain::set(int value, int id) {
    if (id > varp.length()) {
        return;
    }
    varp[id] = value;
    Ref<LongNode> node = jcast<LongNode>(pendingVarpTimers->get((int64_t)id));
    if (node == nullptr) {
        node = jnew<LongNode>(INT64_C(4611686018427387905));
        pendingVarpTimers->put(node, (int64_t)id);
    } else if (node->value != INT64_C(4611686018427387905)) {
        node->value = (MonotonicClock::currentTimeMillis() + INT64_C(500)) | INT64_C(4611686018427387904);
    }
}

void VarpDomain::reset() {
    for (int i = 0; i < VarpTypeList::count; i++) {
        Ref<VarpType> type = VarpTypeList::get(i);
        if (type != nullptr && type->clientCode == 0) {
            varp[i] = 0;
            activeVarps[i] = 0;
        }
    }
    pendingVarpTimers = jnew<HashTable>(16);
}

void VarpDomain::setVarp(int id, int value) {
    activeVarps[id] = value;
    Ref<LongNode> node = jcast<LongNode>(pendingVarpTimers->get((int64_t)id));
    if (node == nullptr) {
        node = jnew<LongNode>(MonotonicClock::currentTimeMillis() + INT64_C(500));
        pendingVarpTimers->put(node, (int64_t)id);
    } else {
        node->value = MonotonicClock::currentTimeMillis() + INT64_C(500);
    }
}

int VarpDomain::getVarbit(int id) {
    Ref<VarbitType> type = VarbitTypeList::get(id);
    int baseVar = type->baseVar;
    int endBit = type->endBit;
    int startBit = type->startBit;
    int mask = BIT_MASKS[endBit - startBit];
    return (jvm::ishr(activeVarps[baseVar], startBit)) & mask;
}

void VarpDomain::setVarbitClient(int id, int value) {
    Ref<VarbitType> type = VarbitTypeList::get(id);
    int endBit = type->endBit;
    int startBit = type->startBit;
    int baseVar = type->baseVar;
    int mask = BIT_MASKS[endBit - startBit];
    if ((value < 0) || (value > mask)) {
        value = 0;
    }
    mask = jvm::ishl(mask, startBit);
    setVarp(baseVar, (mask & (jvm::ishl(value, startBit))) | (activeVarps[baseVar] & ~mask));
}

void VarpDomain::setVarbit(int value, int id) {
    Ref<VarbitType> type = VarbitTypeList::get(id);
    int baseVar = type->baseVar;
    int endBit = type->endBit;
    int startBit = type->startBit;
    int mask = BIT_MASKS[endBit - startBit];
    if ((value < 0) || (mask < value)) {
        value = 0;
    }
    mask = jvm::ishl(mask, startBit);
    VarpDomain::set(((jvm::ishl(value, startBit)) & mask) | (~mask & VarpDomain::varp[baseVar]), baseVar);
}

void VarpDomain::refreshMagicVarp(int id) {
    InterfaceList::redrawActiveInterfaces();
    AreaSoundManager::updateMulti();
    int clientCode = VarpTypeList::get(id)->clientCode;
    if (clientCode == 0) {
        return;
    }
    int value = activeVarps[id];
    if (clientCode == 6) {
        chatEffectsDisabled = value;
    }
    if (clientCode == 5) {
        mouseButtons = value;
    }
    if (clientCode == 9) {
        inserting = value;
    }
}

int VarpDomain::poll(bool first) {
    int64_t now = MonotonicClock::currentTimeMillis();
    for (Ref<LongNode> node = first ? jcast<LongNode>(pendingVarpTimers->head()) : jcast<LongNode>(pendingVarpTimers->next()); node != nullptr; node = jcast<LongNode>(pendingVarpTimers->next())) {
        if ((node->value & INT64_C(4611686018427387903)) < now) {
            if ((node->value & INT64_C(4611686018427387904)) != INT64_C(0)) {
                int id = (int)node->key;
                activeVarps[id] = varp[id];
                node->unlink();
                return id;
            }
            node->unlink();
        }
    }
    return -1;
}

void VarpDomain::clinit() {
    updatedVarps = JArray<int>(32);
    varp = JArray<int>(3500);
    activeVarps = JArray<int>(3500);
    NULL_STRING = JagString::text("null");
    BIT_MASKS = JArray<int>(32);
    pendingVarpTimers = jnew<HashTable>(16);
    {
        int value = 2;
        for (int i = 0; i < 32; i++) {
            VarpDomain::BIT_MASKS[i] = value - 1;
            value += value;
        }
    }
}

} // namespace rt4
