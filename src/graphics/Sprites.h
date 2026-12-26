#ifndef RT4_SPRITES_H
#define RT4_SPRITES_H

#include "core/Array.h"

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
    static Array<Ref<Sprite>> mapdots;
    static Array<Ref<Sprite>> mapmarkhints;
    static Array<Ref<Sprite>> hintMapEdge;
    static Array<Ref<Sprite>> mapfuncs;             // the maps' icons
    static Array<Ref<SoftwareSprite>> mapfunctions;  // the same for the world map
    static Array<Ref<Sprite>> hitmarks;
    static Array<Ref<Sprite>> hitbars;
    static Array<Ref<Sprite>> headiconPks;
    static Array<Ref<Sprite>> headiconPrayers;
    static Array<Ref<Sprite>> headhints;
    static Array<Ref<Sprite>> crosses;  // where the player has clicked
    static Array<Ref<IndexedSprite>> scrollbars;
    static Array<Ref<IndexedSprite>> nameIcons;
    static Array<Ref<SoftwareIndexedSprite>> floorShadows;  // only in HD

    static const int TOTAL;
    static void init(const Ref<Js5>& archive);     // finds them
    static int getReady(const Ref<Js5>& archive);  // how many of the total have come; asks for the others
    static void load(const Ref<Js5>& archive);
    static void clear();
};

} // namespace rt4

#endif
