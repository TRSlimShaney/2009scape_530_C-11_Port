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
    static Ref<SoftLruHashTable> types;
    static Ref<SoftLruHashTable> models;
    static Ref<SoftLruHashTable> objectSpriteCache;
    static bool allowMembers;
    static Ref<Js5> modelsArchive;
    static Ref<SoftwareFont> font;
    static JArray<Ref<JagString>> defaultOps;
    static JArray<Ref<JagString>> defaultIops;
    static int capacity;
    static Ref<Js5> archive;

    ObjTypeList();
    virtual ~ObjTypeList();

    static void init(Ref<Js5> objArchive, Ref<SoftwareFont> softwareFont, Ref<Js5> modelsJs5);
    static Ref<ObjType> get(int id);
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
