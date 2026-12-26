#include "config/SpotAnimTypeList.h"

#include "config/ConfigList.inl"
#include "config/SpotAnimType.h"
#include "core/Object.h"
#include "graphics/Model.h"

namespace rt4 {

template class ConfigList<SpotAnimTypeList, SpotAnimType>;

ObjectCache<Ref<Model>> SpotAnimTypeList::models(30);
Ref<Js5> SpotAnimTypeList::modelsArchive;

void SpotAnimTypeList::init(const Ref<Js5>& modelsJs5, const Ref<Js5>& spotAnimJs5) {
    modelsArchive = modelsJs5;
    archive = spotAnimJs5;
}

void SpotAnimTypeList::clear() {
    ConfigList::clear();
    models.clear();
}

void SpotAnimTypeList::clean() {
    ConfigList::clean();
    models.clean(MAX_AGE);
}

void SpotAnimTypeList::removeOld() {
    ConfigList::removeOld();
    models.removeOld();
}

} // namespace rt4
