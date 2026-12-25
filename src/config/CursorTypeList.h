#ifndef RT4_CURSORTYPELIST_H
#define RT4_CURSORTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class SoftwareSprite;
class CursorType;
class Js5;

class CursorTypeList {
public:
    static ObjectCache<Ref<CursorType>> types;
    static ObjectCache<Ref<SoftwareSprite>> sprites;
    static Ref<Js5> archive;
    static Ref<Js5> spritesArchive;

    static void init(Ref<Js5> cursorArchive, Ref<Js5> spriteArchive);
    static Ref<CursorType> get(int id);
    static void clear();
    static void clean();
    static void removeOld();
};

} // namespace rt4

#endif
