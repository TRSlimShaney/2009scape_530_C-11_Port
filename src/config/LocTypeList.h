#ifndef RT4_LOCTYPELIST_H
#define RT4_LOCTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Entity;
class Js5;
class LocType;

class LocTypeList {
public:
    static ObjectCache<Ref<LocType>> types;
    static ObjectCache<Ref<Entity>> rawModelCache;
    static ObjectCache<Ref<jvm::JObject>> staticEntityCache;
    static ObjectCache<Ref<Entity>> animatedEntityCache;
    static bool allowMembers;
    static Ref<Js5> locsArchive;
    static Ref<Js5> modelsArchive;

    static Ref<LocType> get(int id);
    static int getGroupId(int id);
    static int getFileId(int id);
    static void init(Ref<Js5> locsJs5, Ref<Js5> modelsJs5);
    static void removeOld();
    static void clean();
    static void clear();
    static void setAllowMembers(bool allow);
};

} // namespace rt4

#endif
