#ifndef RT4_OBJTYPELIST_H
#define RT4_OBJTYPELIST_H

#include "config/ConfigList.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Model;
class ObjType;
class SoftwareFont;
class Sprite;

class ObjTypeList : public ConfigList<ObjTypeList, ObjType> {
public:
    static ObjectCache<Ref<Model>> models;
    static ObjectCache<Ref<Sprite>> objectSpriteCache;
    static Ref<Js5> modelsArchive;
    static Ref<SoftwareFont> font;
    static int capacity;

    static void init(const Ref<Js5>& objArchive, const Ref<SoftwareFont>& softwareFont, const Ref<Js5>& modelsJs5);
    // Off on a free world, where members' things show and do less.
    static void setAllowMembers(bool allow);
    static void clear();
    static void clean();
    static void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 8;
    static Ref<ObjType> create(int id);

    static bool allowMembers;
    static UniqueArray<Text> defaultOps;
    static UniqueArray<Text> defaultIops;
};

extern template class ConfigList<ObjTypeList, ObjType>;

} // namespace rt4

#endif
