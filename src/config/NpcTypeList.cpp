#include "config/NpcTypeList.h"

#include "config/ConfigList.inl"
#include "config/NpcType.h"
#include "core/Object.h"
#include "graphics/Model.h"

namespace rt4 {

template class ConfigList<NpcTypeList, NpcType>;


void NpcTypeList::init(Js5& modelsJs5, Js5& npcJs5) {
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

void NpcTypeList::removeUnused() { models.removeUnused(); }

void NpcTypeList::removeOld() {
    ConfigList::removeOld();
    models.removeOld();
    headModels.removeOld();
}

} // namespace rt4
