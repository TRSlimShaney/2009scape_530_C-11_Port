#include "config/LocTypeList.h"

#include "cache/Js5.h"
#include "config/LocType.h"
#include "core/Buffer.h"
#include "core/JagString.h"
#include "world/Entity.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<LocType>> LocTypeList::types(64);
ObjectCache<Ref<Entity>> LocTypeList::rawModelCache(500);
ObjectCache<Ref<jvm::JObject>> LocTypeList::staticEntityCache(30);
ObjectCache<Ref<Entity>> LocTypeList::animatedEntityCache(50);
bool LocTypeList::allowMembers;
Ref<Js5> LocTypeList::locsArchive;
Ref<Js5> LocTypeList::modelsArchive;

Ref<LocType> LocTypeList::get(int id) {
    Ref<LocType> loc = types.get((int64_t)id);
    if (loc != nullptr) {
        return loc;
    }
    JArray<int8_t> data = locsArchive->fetchFile(getGroupId(id), getFileId(id));
    loc = jnew<LocType>();
    loc->id = id;
    if (data != nullptr) {
        loc->decode(jnew<Buffer>(data));
    }
    loc->postDecode();
    if (!allowMembers && loc->members) {
        loc->ops = nullptr;
    }
    if (loc->breakroutefinding) {
        loc->blockwalk = 0;
        loc->blockrange = false;
    }
    types.put(loc, (int64_t)id);
    return loc;
}

int LocTypeList::getGroupId(int id) {
    return jvm::iushr(id, 8);
}

int LocTypeList::getFileId(int id) {
    return id & 0xFF;
}

void LocTypeList::init(Ref<Js5> locsJs5, Ref<Js5> modelsJs5) {
    allowMembers = true;
    modelsArchive = modelsJs5;
    locsArchive = locsJs5;
}

void LocTypeList::removeOld() {
    types.removeOld();
    rawModelCache.removeOld();
    staticEntityCache.removeOld();
    animatedEntityCache.removeOld();
}

void LocTypeList::clean() {
    types.clean(5);
    rawModelCache.clean(5);
    staticEntityCache.clean(5);
    animatedEntityCache.clean(5);
}

void LocTypeList::clear() {
    types.clear();
    rawModelCache.clear();
    staticEntityCache.clear();
    animatedEntityCache.clear();
}

void LocTypeList::setAllowMembers(bool allow) {
    if (allow != allowMembers) {
        allowMembers = allow;
        clear();
    }
}

} // namespace rt4
