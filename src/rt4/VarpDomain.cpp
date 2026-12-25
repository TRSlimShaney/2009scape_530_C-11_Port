#include "rt4/VarpDomain.h"

#include "rt4/AreaSoundManager.h"
#include "rt4/HashTable.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/LongNode.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Node.h"
#include "rt4/VarbitType.h"
#include "rt4/VarbitTypeList.h"
#include "rt4/VarpType.h"
#include "rt4/VarpTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> VarpDomain::updatedVarps;
jvm::JArray<int> VarpDomain::varp;
jvm::JArray<int> VarpDomain::activeVarps;
jvm::Ref<JagString> VarpDomain::NULL_STRING;
jvm::JArray<int> VarpDomain::BIT_MASKS;
int VarpDomain::updatedVarpsWriterIndex = 0;
jvm::Ref<HashTable> VarpDomain::pendingVarpTimers;
int VarpDomain::chatEffectsDisabled = 0;
int VarpDomain::mouseButtons = 0;
int VarpDomain::inserting = 0;

VarpDomain::VarpDomain() {
}

VarpDomain::~VarpDomain() {
}

void VarpDomain::set(int value, int id) {
    (void)0;
    if (id > varp.length()) {
        return;
    }
    varp[id] = value;
    jvm::Ref<LongNode> node = jvm::jcast<LongNode>(pendingVarpTimers->get((int64_t)id));
    if (node == nullptr) {
        node = jvm::jnew<LongNode>(INT64_C(4611686018427387905));
        pendingVarpTimers->put(node, (int64_t)id);
    } else if (node->value != INT64_C(4611686018427387905)) {
        node->value = (MonotonicClock::currentTimeMillis() + INT64_C(500)) | INT64_C(4611686018427387904);
    }
}

void VarpDomain::reset() {
    for (int i = 0; i < VarpTypeList::count; i++) {
        jvm::Ref<VarpType> type = VarpTypeList::get(i);
        if (type != nullptr && type->clientCode == 0) {
            varp[i] = 0;
            activeVarps[i] = 0;
        }
    }
    pendingVarpTimers = jvm::jnew<HashTable>(16);
}

void VarpDomain::setVarp(int id, int value) {
    activeVarps[id] = value;
    jvm::Ref<LongNode> node = jvm::jcast<LongNode>(pendingVarpTimers->get((int64_t)id));
    if (node == nullptr) {
        node = jvm::jnew<LongNode>(MonotonicClock::currentTimeMillis() + INT64_C(500));
        pendingVarpTimers->put(node, (int64_t)id);
    } else {
        node->value = MonotonicClock::currentTimeMillis() + INT64_C(500);
    }
}

int VarpDomain::getVarbit(int id) {
    jvm::Ref<VarbitType> type = VarbitTypeList::get(id);
    int baseVar = type->baseVar;
    int endBit = type->endBit;
    int startBit = type->startBit;
    int mask = BIT_MASKS[endBit - startBit];
    return (jvm::ishr(activeVarps[baseVar], startBit)) & mask;
}

void VarpDomain::setVarbitClient(int id, int value) {
    jvm::Ref<VarbitType> type = VarbitTypeList::get(id);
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
    jvm::Ref<VarbitType> type = VarbitTypeList::get(id);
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
    for (jvm::Ref<LongNode> node = first ? jvm::jcast<LongNode>(pendingVarpTimers->head()) : jvm::jcast<LongNode>(pendingVarpTimers->next()); node != nullptr; node = jvm::jcast<LongNode>(pendingVarpTimers->next())) {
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

// static initializers, in Java's textual order
void VarpDomain::clinit() {
    updatedVarps = jvm::JArray<int>(32);
    varp = jvm::JArray<int>(3500);
    activeVarps = jvm::JArray<int>(3500);
    NULL_STRING = JagString::parse(jvm::String("null"));
    BIT_MASKS = jvm::JArray<int>(32);
    pendingVarpTimers = jvm::jnew<HashTable>(16);
    {
        int value = 2;
        for (int i = 0; i < 32; i++) {
            VarpDomain::BIT_MASKS[i] = value - 1;
            value += value;
        }
    }
}

} // namespace rt4
