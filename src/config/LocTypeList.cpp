#include "config/LocTypeList.h"

#include "client/Client.h"
#include "config/ConfigList.inl"
#include "config/LocType.h"
#include "core/Object.h"
#include "core/Text.h"
#include "world/LocModels.h"
#include "world/SceneGraph.h"

namespace rt4 {

template class ConfigList<LocTypeList, LocType>;


void LocTypeList::init(Js5& locsJs5, Js5& modelsJs5) {
    allowMembers = true;
    modelsArchive = modelsJs5;
    archive = locsJs5;
}

void LocTypeList::prepare(LocType& loc) { loc.takesLastModels = theClient().scene.levelsHidden; }

Ref<LocType> LocTypeList::create(int id) {
    Ref<LocType> loc = ConfigList::create(id);
    if (!allowMembers && loc->members) loc->ops.clear();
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
    theClient().locModels.clear();
}

void LocTypeList::clean() {
    ConfigList::clean();
    theClient().locModels.clean(MAX_AGE);
}

void LocTypeList::removeOld() {
    ConfigList::removeOld();
    theClient().locModels.removeOld();
}

} // namespace rt4
