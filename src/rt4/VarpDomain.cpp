// rt4/VarpDomain.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- VarpDomain ------------------------------------------------------------

jvm::JArray<jint> VarpDomain::updatedVarps;
jvm::JArray<jint> VarpDomain::varp;
jvm::JArray<jint> VarpDomain::activeVarps;
jvm::Ref<JagString> VarpDomain::NULL_STRING;
jvm::JArray<jint> VarpDomain::BIT_MASKS;
jint VarpDomain::updatedVarpsWriterIndex = 0;
jvm::Ref<HashTable> VarpDomain::pendingVarpTimers;
jint VarpDomain::chatEffectsDisabled = 0;
jint VarpDomain::mouseButtons = 0;
jint VarpDomain::inserting = 0;

VarpDomain::VarpDomain() {
}

VarpDomain::~VarpDomain() {
}

// client!nh.a (BII)V
void VarpDomain::set(jint value, jint id) {
    RT4_NOT_PORTED("VarpDomain.set(int, int)");
    /* Java:
    {
        PluginRepository.OnVarpUpdate(id, value);

        if (id > varp.length) return;

        varp[id] = value;
        LongNode node = (LongNode) pendingVarpTimers.get(id);
        if (node == null) {
            node = new LongNode(4611686018427387905L);
            pendingVarpTimers.put(node, id);
        } else if (node.value != 4611686018427387905L) {
            node.value = MonotonicClock.currentTimeMillis() + 500L | 0x4000000000000000L;
        }
    }
    */
}

// client!aj.i (I)V
void VarpDomain::reset() {
    for (jint i = 0; i < VarpTypeList::count; i++) {
        jvm::Ref<VarpType> type = VarpTypeList::get(i);
        if (type != nullptr && type->clientCode == 0) {
            VarpDomain::varp[i] = 0;
            VarpDomain::activeVarps[i] = 0;
        }
    }
    VarpDomain::pendingVarpTimers = jvm::jnew<HashTable>(16);
}

// client!li.a (III)V
void VarpDomain::setVarp(jint id, jint value) {
    VarpDomain::activeVarps[id] = value;
    jvm::Ref<LongNode> node = jvm::jcast<LongNode>(VarpDomain::pendingVarpTimers->get((jlong)id));
    if (node == nullptr) {
        node = jvm::jnew<LongNode>(MonotonicClock::currentTimeMillis() + INT64_C(500));
        VarpDomain::pendingVarpTimers->put(node, (jlong)id);
    } else {
        node->value = MonotonicClock::currentTimeMillis() + INT64_C(500);
    }
}

// client!me.a (II)I
jint VarpDomain::getVarbit(jint id) {
    jvm::Ref<VarbitType> type = VarbitTypeList::get(id);
    jint baseVar = type->baseVar;
    jint endBit = type->endBit;
    jint startBit = type->startBit;
    jint mask = VarpDomain::BIT_MASKS[endBit - startBit];
    return (jvm::ishr(VarpDomain::activeVarps[baseVar], startBit)) & mask;
}

// client!qg.a (IZI)V
void VarpDomain::setVarbitClient(jint id, jint value) {
    jvm::Ref<VarbitType> type = VarbitTypeList::get(id);
    jint endBit = type->endBit;
    jint startBit = type->startBit;
    jint baseVar = type->baseVar;
    jint mask = VarpDomain::BIT_MASKS[endBit - startBit];
    if ((value < 0) || (value > mask)) {
        value = 0;
    }
    mask = jvm::ishl(mask, startBit);
    VarpDomain::setVarp(baseVar, (mask & (jvm::ishl(value, startBit))) | (VarpDomain::activeVarps[baseVar] & ~mask));
}

// client!wd.a (BII)V
void VarpDomain::setVarbit(jint value, jint id) {
    jvm::Ref<VarbitType> type = VarbitTypeList::get(id);
    jint baseVar = type->baseVar;
    jint endBit = type->endBit;
    jint startBit = type->startBit;
    jint mask = VarpDomain::BIT_MASKS[endBit - startBit];
    if ((value < 0) || (mask < value)) {
        value = 0;
    }
    mask = jvm::ishl(mask, startBit);
    VarpDomain::set(((jvm::ishl(value, startBit)) & mask) | (~mask & VarpDomain::varp[baseVar]), baseVar);
}

// client!gl.a (II)V
void VarpDomain::refreshMagicVarp(jint id) {
    InterfaceList::redrawActiveInterfaces();
    AreaSoundManager::updateMulti();
    jint clientCode = VarpTypeList::get(id)->clientCode;
    if (clientCode == 0) {
        return;
    }
    jint value = VarpDomain::activeVarps[id];
    if (clientCode == 6) {
        VarpDomain::chatEffectsDisabled = value;
    }
    if (clientCode == 5) {
        VarpDomain::mouseButtons = value;
    }
    if (clientCode == 9) {
        VarpDomain::inserting = value;
    }
}

// client!cn.a (ZI)I
jint VarpDomain::poll(jboolean first) {
    jlong now = MonotonicClock::currentTimeMillis();
    for (jvm::Ref<LongNode> node = first ? jvm::jcast<LongNode>(VarpDomain::pendingVarpTimers->head()) : jvm::jcast<LongNode>(VarpDomain::pendingVarpTimers->next()); node != nullptr; node = jvm::jcast<LongNode>(VarpDomain::pendingVarpTimers->next())) {
        if ((node->value & INT64_C(4611686018427387903)) < now) {
            if ((node->value & INT64_C(4611686018427387904)) != INT64_C(0)) {
                jint id = (jint)node->key;
                VarpDomain::activeVarps[id] = VarpDomain::varp[id];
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
    updatedVarps = jvm::JArray<jint>(32);
    varp = jvm::JArray<jint>(3500);
    activeVarps = jvm::JArray<jint>(3500);
    NULL_STRING = JagString::parse(jvm::String("null"));
    BIT_MASKS = jvm::JArray<jint>(32);
    pendingVarpTimers = jvm::jnew<HashTable>(16);
    {
        jint value = 2;
        for (jint i = 0; i < 32; i++) {
            VarpDomain::BIT_MASKS[i] = value - 1;
            value += value;
        }
    }
}


} // namespace rt4
