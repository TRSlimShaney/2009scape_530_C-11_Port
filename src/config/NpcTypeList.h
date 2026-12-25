#ifndef RT4_NPCTYPELIST_H
#define RT4_NPCTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Model;
class Js5;
class NpcType;

class NpcTypeList {
public:
    static ObjectCache<Ref<NpcType>> types;
    static ObjectCache<Ref<Model>> models;
    static ObjectCache<Ref<Model>> headModels;
    static Ref<Js5> modelsArchive;
    static Ref<Js5> archive;

    static void init(Ref<Js5> modelsJs5, Ref<Js5> npcJs5);
    static Ref<NpcType> get(int id);
    static void removeOld();
    static void clear();
    static void clean();
    static int getGroupId(int id);
    static int getFileId(int id);
    static void clearModels();
    static void clearHeadModels();
};

} // namespace rt4

#endif
