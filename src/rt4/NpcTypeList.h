#ifndef RT4_NPCTYPELIST_H
#define RT4_NPCTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class NpcType;
class SoftLruHashTable;

class NpcTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<SoftLruHashTable> models;
    static jvm::Ref<SoftLruHashTable> headModels;
    static jvm::Ref<Js5> modelsArchive;
    static jvm::Ref<Js5> archive;

    NpcTypeList();
    virtual ~NpcTypeList();

    static void init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> npcJs5);
    static jvm::Ref<NpcType> get(int id);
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
