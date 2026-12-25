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

jvm::Ref<SoftLruHashTable> NpcTypeList::types;
jvm::Ref<SoftLruHashTable> NpcTypeList::models;
jvm::Ref<SoftLruHashTable> NpcTypeList::headModels;
jvm::Ref<Js5> NpcTypeList::modelsArchive;
jvm::Ref<Js5> NpcTypeList::archive;

NpcTypeList::NpcTypeList() {
}

NpcTypeList::~NpcTypeList() {
}

void NpcTypeList::init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> npcJs5) {
    modelsArchive = modelsJs5;
    archive = npcJs5;
}

jvm::Ref<NpcType> NpcTypeList::get(int id) {
    jvm::Ref<NpcType> npc = jvm::jcast<NpcType>(types->get((int64_t)id));
    if (npc != nullptr) {
        return npc;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    npc = jvm::jnew<NpcType>();
    npc->id = id;
    if (data != nullptr) {
        npc->decode(jvm::jnew<Buffer>(data));
    }
    npc->postDecode();
    types->put(npc, (int64_t)id);
    return npc;
}

void NpcTypeList::removeSoft() {
    types->removeSoft();
    models->removeSoft();
    headModels->removeSoft();
}

void NpcTypeList::clear() {
    types->clear();
    models->clear();
    headModels->clear();
}

void NpcTypeList::clean() {
    types->clean(5);
    models->clean(5);
    headModels->clean(5);
}

int NpcTypeList::getGroupId(int id) {
    return jvm::iushr(id, 7);
}

int NpcTypeList::getFileId(int id) {
    return id & 0x7F;
}

void NpcTypeList::clearModels() {
    models->clear();
}

void NpcTypeList::clearHeadModels() {
    headModels->clear();
}

// static initializers, in Java's textual order
void NpcTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    models = jvm::jnew<SoftLruHashTable>(50);
    headModels = jvm::jnew<SoftLruHashTable>(5);
}

} // namespace rt4
