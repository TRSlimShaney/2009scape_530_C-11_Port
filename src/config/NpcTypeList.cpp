#include "config/NpcTypeList.h"

#include "config/ConfigList.inl"
#include "config/NpcType.h"
#include "core/Object.h"
#include "graphics/Model.h"

namespace rt4 {

template class ConfigList<NpcTypeList, NpcType>;

ObjectCache<Ref<Model>> NpcTypeList::models(50);
ObjectCache<Ref<Model>> NpcTypeList::headModels(5);
Ref<Js5> NpcTypeList::modelsArchive;

void NpcTypeList::init(const Ref<Js5>& modelsJs5, const Ref<Js5>& npcJs5) {
    modelsArchive = modelsJs5;
    archive = npcJs5;
}

void NpcTypeList::clear() {
    ConfigList::clear();
    models.clear();
    headModels.clear();
}

void NpcTypeList::clean() {
    ConfigList::clean();
    models.clean(MAX_AGE);
    headModels.clean(MAX_AGE);
}

void NpcTypeList::removeOld() {
    ConfigList::removeOld();
    models.removeOld();
    headModels.removeOld();
}

} // namespace rt4
