#ifndef RT4_MSITYPELIST_H
#define RT4_MSITYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class SoftwareIndexedSprite;
class Js5;
class MsiType;

class MsiTypeList {
public:
    static ObjectCache<Ref<MsiType>> types;
    static ObjectCache<Ref<SoftwareIndexedSprite>> sprites;
    static Ref<Js5> archive;
    static Ref<Js5> spritesArchive;
    static int blueDelta;
    static int greenDelta;
    static int redDelta;

    static Ref<MsiType> get(int id);
    static void init(Ref<Js5> js5, Ref<Js5> spriteJs5);
    static void clear();
    static void removeOld();
    static void clean();
};

} // namespace rt4

#endif
