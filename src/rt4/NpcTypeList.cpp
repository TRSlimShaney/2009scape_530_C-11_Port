// rt4/NpcTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/NpcTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/NpcType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- NpcTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> NpcTypeList::types;
jvm::Ref<SoftLruHashTable> NpcTypeList::models;
jvm::Ref<SoftLruHashTable> NpcTypeList::headModels;
jvm::Ref<Js5> NpcTypeList::modelsArchive;
jvm::Ref<Js5> NpcTypeList::archive;

NpcTypeList::NpcTypeList() {
}

NpcTypeList::~NpcTypeList() {
}

// client!h.a (Lclient!ve;Lclient!ve;Z)V
void NpcTypeList::init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> npcJs5) {
    NpcTypeList::modelsArchive = modelsJs5;
    NpcTypeList::archive = npcJs5;
}

// client!rg.b (II)Lclient!me;
jvm::Ref<NpcType> NpcTypeList::get(jint id) {
    jvm::Ref<NpcType> npc = jvm::jcast<NpcType>(NpcTypeList::types->get((jlong)id));
    if (npc != nullptr) {
        return npc;
    }
    jvm::JArray<jbyte> data = NpcTypeList::archive->fetchFile(NpcTypeList::getGroupId(id), NpcTypeList::getFileId(id));
    npc = jvm::jnew<NpcType>();
    npc->id = id;
    if (data != nullptr) {
        npc->decode(jvm::jnew<Buffer>(data));
    }
    npc->postDecode();
    NpcTypeList::types->put(npc, (jlong)id);
    return npc;
}

// client!t.b (B)V
void NpcTypeList::removeSoft() {
    NpcTypeList::types->removeSoft();
    NpcTypeList::models->removeSoft();
    NpcTypeList::headModels->removeSoft();
}

// client!qi.e (B)V
void NpcTypeList::clear() {
    NpcTypeList::types->clear();
    NpcTypeList::models->clear();
    NpcTypeList::headModels->clear();
}

// client!ra.c (BI)V
void NpcTypeList::clean() {
    NpcTypeList::types->clean(5);
    NpcTypeList::models->clean(5);
    NpcTypeList::headModels->clean(5);
}

// client!em.a (II)I
jint NpcTypeList::getGroupId(jint id) {
    return jvm::iushr(id, 7);
}

// client!oe.a (IZ)I
jint NpcTypeList::getFileId(jint id) {
    return id & 0x7F;
}

// client!wj.b (I)V
void NpcTypeList::clearModels() {
    NpcTypeList::models->clear();
}

// client!ba.e (I)V
void NpcTypeList::clearHeadModels() {
    NpcTypeList::headModels->clear();
}

// static initializers, in Java's textual order
void NpcTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    models = jvm::jnew<SoftLruHashTable>(50);
    headModels = jvm::jnew<SoftLruHashTable>(5);
}


} // namespace rt4
