#ifndef RT4_OBJTYPELIST_H
#define RT4_OBJTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5;
class ObjType;
class SoftLruHashTable;
class SoftwareFont;

class ObjTypeList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> types;
    static jvm::Ref<SoftLruHashTable> models;
    static jvm::Ref<SoftLruHashTable> objectSpriteCache;
    static bool allowMembers;
    static jvm::Ref<Js5> modelsArchive;
    static jvm::Ref<SoftwareFont> font;
    static jvm::JArray<jvm::Ref<JagString> > defaultOps;
    static jvm::JArray<jvm::Ref<JagString> > defaultIops;
    static int capacity;
    static jvm::Ref<Js5> archive;

    ObjTypeList();
    virtual ~ObjTypeList();

    static void init(jvm::Ref<Js5> objArchive, jvm::Ref<SoftwareFont> softwareFont, jvm::Ref<Js5> modelsJs5);
    static jvm::Ref<ObjType> get(int id);
    static void removeSoft();
    static void clear();
    static void clean();
    static void setAllowMembers(bool allow);
    static void clearModels();
    static void clearSprites();
    static int getFileId(int id);
    static int getGroupId(int id);

    static void clinit();
};

} // namespace rt4

#endif
