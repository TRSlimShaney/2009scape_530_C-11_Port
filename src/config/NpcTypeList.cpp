#include "config/NpcTypeList.h"

#include "cache/Js5.h"
#include "config/NpcType.h"
#include "core/Buffer.h"
#include "graphics/Model.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<NpcType>> NpcTypeList::types(64);
ObjectCache<Ref<Model>> NpcTypeList::models(50);
ObjectCache<Ref<Model>> NpcTypeList::headModels(5);
Ref<Js5> NpcTypeList::modelsArchive;
Ref<Js5> NpcTypeList::archive;

void NpcTypeList::init(Ref<Js5> modelsJs5, Ref<Js5> npcJs5) {
    modelsArchive = modelsJs5;
    archive = npcJs5;
}

Ref<NpcType> NpcTypeList::get(int id) {
    Ref<NpcType> npc = types.get((int64_t)id);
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
    types.put(npc, (int64_t)id);
    return npc;
}

void NpcTypeList::removeOld() {
    types.removeOld();
    models.removeOld();
    headModels.removeOld();
}

void NpcTypeList::clear() {
    types.clear();
    models.clear();
    headModels.clear();
}

void NpcTypeList::clean() {
    types.clean(5);
    models.clean(5);
    headModels.clean(5);
}

int NpcTypeList::getGroupId(int id) {
    return jvm::iushr(id, 7);
}

int NpcTypeList::getFileId(int id) {
    return id & 0x7F;
}

void NpcTypeList::clearModels() {
    models.clear();
}

void NpcTypeList::clearHeadModels() {
    headModels.clear();
}

} // namespace rt4
