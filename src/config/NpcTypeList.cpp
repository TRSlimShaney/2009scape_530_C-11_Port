#include "config/NpcTypeList.h"

#include "cache/Js5.h"
#include "config/NpcType.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> NpcTypeList::types;
Ref<SoftLruHashTable> NpcTypeList::models;
Ref<SoftLruHashTable> NpcTypeList::headModels;
Ref<Js5> NpcTypeList::modelsArchive;
Ref<Js5> NpcTypeList::archive;

void NpcTypeList::init(Ref<Js5> modelsJs5, Ref<Js5> npcJs5) {
    modelsArchive = modelsJs5;
    archive = npcJs5;
}

Ref<NpcType> NpcTypeList::get(int id) {
    Ref<NpcType> npc = jcast<NpcType>(types->get((int64_t)id));
    if (npc != nullptr) {
        return npc;
    }
    JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    npc = jnew<NpcType>();
    npc->id = id;
    if (data != nullptr) {
        npc->decode(jnew<Buffer>(data));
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

void NpcTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
    models = jnew<SoftLruHashTable>(50);
    headModels = jnew<SoftLruHashTable>(5);
}

} // namespace rt4
