#ifndef RT4_LOCTYPELIST_H
#define RT4_LOCTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class LocType;
class SoftLruHashTable;

class LocTypeList : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<SoftLruHashTable> rawModelCache;
    static Ref<SoftLruHashTable> staticEntityCache;
    static Ref<SoftLruHashTable> animatedEntityCache;
    static bool allowMembers;
    static Ref<Js5> locsArchive;
    static Ref<Js5> modelsArchive;

    LocTypeList();
    virtual ~LocTypeList();

    static Ref<LocType> get(int id);
    static int getGroupId(int id);
    static int getFileId(int id);
    static void init(Ref<Js5> locsJs5, Ref<Js5> modelsJs5);
    static void removeSoft();
    static void clean();
    static void clear();
    static void setAllowMembers(bool allow);

    static void clinit();
};

} // namespace rt4

#endif
