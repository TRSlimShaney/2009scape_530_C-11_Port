#ifndef RT4_SPRITES_H
#define RT4_SPRITES_H

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class IndexedSprite;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

// The pictures that the client itself draws, not the interfaces of the cache.
class Sprites {
public:
    static Ref<Sprite> compass;
    static Ref<Sprite> mapflags;
    static UniqueArray<Ref<Sprite>> mapdots;
    static UniqueArray<Ref<Sprite>> mapmarkhints;
    static UniqueArray<Ref<Sprite>> hintMapEdge;
    static UniqueArray<Ref<Sprite>> mapfuncs;             // the maps' icons
    static UniqueArray<Ref<SoftwareSprite>> mapfunctions;  // the same for the world map
    static UniqueArray<Ref<Sprite>> hitmarks;
    static UniqueArray<Ref<Sprite>> hitbars;
    static UniqueArray<Ref<Sprite>> headiconPks;
    static UniqueArray<Ref<Sprite>> headiconPrayers;
    static UniqueArray<Ref<Sprite>> headhints;
    static UniqueArray<Ref<Sprite>> crosses;  // where the player has clicked
    static UniqueArray<Ref<IndexedSprite>> scrollbars;
    static UniqueArray<Ref<IndexedSprite>> nameIcons;
    static UniqueArray<Ref<SoftwareIndexedSprite>> floorShadows;  // only in HD

    static const int TOTAL;
    static void init(const Ref<Js5>& archive);     // finds them
    static int getReady(const Ref<Js5>& archive);  // how many of the total have come; asks for the others
    static void load(const Ref<Js5>& archive);
    static void clear();
};

} // namespace rt4

#endif
