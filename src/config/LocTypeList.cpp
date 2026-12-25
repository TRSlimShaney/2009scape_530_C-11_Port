#include "config/LocTypeList.h"

#include "config/ConfigList.inl"
#include "config/LocType.h"
#include "core/Text.h"
#include "world/Entity.h"

namespace rt4 {

template class ConfigList<LocTypeList, LocType>;

ObjectCache<Ref<Entity>> LocTypeList::rawModelCache(500);
ObjectCache<Ref<jvm::JObject>> LocTypeList::staticEntityCache(30);
ObjectCache<Ref<Entity>> LocTypeList::animatedEntityCache(50);
Ref<Js5> LocTypeList::modelsArchive;
bool LocTypeList::allowMembers;

void LocTypeList::init(Ref<Js5> locsJs5, Ref<Js5> modelsJs5) {
    allowMembers = true;
    modelsArchive = modelsJs5;
    archive = locsJs5;
}

Ref<LocType> LocTypeList::create(int id) {
    Ref<LocType> loc = ConfigList::create(id);
    if (!allowMembers && loc->members) loc->ops = nullptr;
    if (loc->breakroutefinding) {
        loc->blockwalk = 0;
        loc->blockrange = false;
    }
    return loc;
}

void LocTypeList::setAllowMembers(bool allow) {
    if (allow != allowMembers) {
        allowMembers = allow;
        clear();
    }
}

void LocTypeList::clear() {
    ConfigList::clear();
    rawModelCache.clear();
    staticEntityCache.clear();
    animatedEntityCache.clear();
}

void LocTypeList::clean() {
    ConfigList::clean();
    rawModelCache.clean(MAX_AGE);
    staticEntityCache.clean(MAX_AGE);
    animatedEntityCache.clean(MAX_AGE);
}

void LocTypeList::removeOld() {
    ConfigList::removeOld();
    rawModelCache.removeOld();
    staticEntityCache.removeOld();
    animatedEntityCache.removeOld();
}

} // namespace rt4
