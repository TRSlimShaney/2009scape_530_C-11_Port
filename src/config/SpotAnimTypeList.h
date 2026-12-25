#ifndef RT4_SPOTANIMTYPELIST_H
#define RT4_SPOTANIMTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Model;
class Js5;
class SpotAnimType;

class SpotAnimTypeList {
public:
    static ObjectCache<Ref<SpotAnimType>> types;
    static ObjectCache<Ref<Model>> models;
    static Ref<Js5> modelsArchive;
    static Ref<Js5> archive;

    static void init(Ref<Js5> modelsJs5, Ref<Js5> spotAnimJs5);
    static Ref<SpotAnimType> get(int id);
    static int getArchiveId(int id);
    static int getFileId(int id);
    static void clean();
    static void clear();
    static void removeOld();
};

} // namespace rt4

#endif
