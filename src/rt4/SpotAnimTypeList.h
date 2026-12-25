#ifndef RT4_SPOTANIMTYPELIST_H
#define RT4_SPOTANIMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class SoftLruHashTable;
class SpotAnimType;

class SpotAnimTypeList : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<SoftLruHashTable> models;
    static Ref<Js5> modelsArchive;
    static Ref<Js5> archive;

    SpotAnimTypeList();
    virtual ~SpotAnimTypeList();

    static void init(Ref<Js5> modelsJs5, Ref<Js5> spotAnimJs5);
    static Ref<SpotAnimType> get(int id);
    static int getArchiveId(int id);
    static int getFileId(int id);
    static void clean();
    static void clear();
    static void removeSoft();

    static void clinit();
};

} // namespace rt4

#endif
