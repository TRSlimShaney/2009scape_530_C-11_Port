#ifndef RT4_NPCTYPELIST_H
#define RT4_NPCTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class NpcType;
class SoftLruHashTable;

class NpcTypeList : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<SoftLruHashTable> models;
    static Ref<SoftLruHashTable> headModels;
    static Ref<Js5> modelsArchive;
    static Ref<Js5> archive;

    NpcTypeList();
    virtual ~NpcTypeList();

    static void init(Ref<Js5> modelsJs5, Ref<Js5> npcJs5);
    static Ref<NpcType> get(int id);
    static void removeSoft();
    static void clear();
    static void clean();
    static int getGroupId(int id);
    static int getFileId(int id);
    static void clearModels();
    static void clearHeadModels();

    static void clinit();
};

} // namespace rt4

#endif
