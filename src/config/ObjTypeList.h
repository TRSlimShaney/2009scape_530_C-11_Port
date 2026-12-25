#ifndef RT4_OBJTYPELIST_H
#define RT4_OBJTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Sprite;
class Model;
class JagString;
class Js5;
class ObjType;
class SoftwareFont;

class ObjTypeList {
public:
    static ObjectCache<Ref<ObjType>> types;
    static ObjectCache<Ref<Model>> models;
    static ObjectCache<Ref<Sprite>> objectSpriteCache;
    static bool allowMembers;
    static Ref<Js5> modelsArchive;
    static Ref<SoftwareFont> font;
    static JArray<Ref<JagString>> defaultOps;
    static JArray<Ref<JagString>> defaultIops;
    static int capacity;
    static Ref<Js5> archive;

    static void init(Ref<Js5> objArchive, Ref<SoftwareFont> softwareFont, Ref<Js5> modelsJs5);
    static Ref<ObjType> get(int id);
    static void removeOld();
    static void clear();
    static void clean();
    static void setAllowMembers(bool allow);
    static void clearModels();
    static void clearSprites();
    static int getFileId(int id);
    static int getGroupId(int id);
};

} // namespace rt4

#endif
