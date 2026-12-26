#include "config/LocTypeList.h"

#include "config/ConfigList.inl"
#include "config/LocType.h"
#include "core/Object.h"
#include "core/Text.h"
#include "world/LocModels.h"

namespace rt4 {

template class ConfigList<LocTypeList, LocType>;

Ref<Js5> LocTypeList::modelsArchive;
bool LocTypeList::allowMembers;

void LocTypeList::init(const Ref<Js5>& locsJs5, const Ref<Js5>& modelsJs5) {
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
    LocModels::clear();
}

void LocTypeList::clean() {
    ConfigList::clean();
    LocModels::clean(MAX_AGE);
}

void LocTypeList::removeOld() {
    ConfigList::removeOld();
    LocModels::removeOld();
}

} // namespace rt4
