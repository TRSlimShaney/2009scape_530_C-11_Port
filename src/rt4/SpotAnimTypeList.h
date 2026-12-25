#ifndef RT4_SPOTANIMTYPELIST_H
#define RT4_SPOTANIMTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class SoftLruHashTable;
class SpotAnimType;

class SpotAnimTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<SoftLruHashTable> models;
    static jvm::Ref<Js5> modelsArchive;
    static jvm::Ref<Js5> archive;

    SpotAnimTypeList();
    virtual ~SpotAnimTypeList();

    static void init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> spotAnimJs5);
    static jvm::Ref<SpotAnimType> get(int id);
    static int getArchiveId(int id);
    static int getFileId(int id);
    static void clean();
    static void clear();
    static void removeSoft();

    static void clinit();
};

} // namespace rt4

#endif
