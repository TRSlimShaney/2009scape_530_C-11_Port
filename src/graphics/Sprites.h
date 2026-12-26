#ifndef RT4_SPRITES_H
#define RT4_SPRITES_H

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class IndexedSprite;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

class Sprites {
public:
    static int p11FullId;
    static int p12FullId;
    static int b12FullId;
    static int mapfunctionId;
    static int hitmarksId;
    static int hitbarId;
    static int headiconsPkId;
    static int headiconsPrayerId;
    static int hintHeadId;
    static int hintMapMarkId;
    static int mapflagId;
    static int crossId;
    static int mapdotsId;
    static int scrollbarId;
    static int nameIconsId;
    static int floorShadowsId;
    static int compassId;
    static int hintMapEdgeId;
    static Array<Ref<SoftwareIndexedSprite>> floorShadows;
    static Array<Ref<SoftwareSprite>> mapfunctions;
    static Array<Ref<Sprite>> hitmarks;
    static Array<Ref<Sprite>> hitbars;
    static Array<Ref<Sprite>> headiconPks;
    static Array<Ref<Sprite>> headiconPrayers;
    static Array<Ref<Sprite>> headhints;
    static Array<Ref<Sprite>> mapmarkhints;
    static Array<Ref<Sprite>> crosses;
    static Ref<Sprite> mapflags;
    static Array<Ref<Sprite>> mapdots;
    static Array<Ref<IndexedSprite>> nameIcons;
    static Array<Ref<IndexedSprite>> scrollbars;
    static Ref<Sprite> compass;
    static Array<Ref<Sprite>> hintMapEdge;
    static Array<Ref<Sprite>> mapfuncs;

    static void init(Ref<Js5> archive);
    static int getReady(Ref<Js5> archive);
    static void load(Ref<Js5> archive);
    static int total();
    static void clear();
};

} // namespace rt4

#endif
