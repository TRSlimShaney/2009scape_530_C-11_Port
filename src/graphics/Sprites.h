#ifndef RT4_SPRITES_H
#define RT4_SPRITES_H

#include <memory>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class IndexedSprite;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

// The pictures that the client itself draws, not the interfaces of the cache.
class Sprites {
    Client& client_;

public:
    explicit Sprites(Client& client);
    ~Sprites();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Sprites.cpp knows

    Ref<Sprite> compass;
    Ref<Sprite> mapflags;
    UniqueArray<Ref<Sprite>> mapdots;
    UniqueArray<Ref<Sprite>> mapmarkhints;
    UniqueArray<Ref<Sprite>> hintMapEdge;
    UniqueArray<Ref<Sprite>> mapfuncs;             // the maps' icons
    UniqueArray<Ref<SoftwareSprite>> mapfunctions;  // the same for the world map
    UniqueArray<Ref<Sprite>> hitmarks;
    UniqueArray<Ref<Sprite>> hitbars;
    UniqueArray<Ref<Sprite>> headiconPks;
    UniqueArray<Ref<Sprite>> headiconPrayers;
    UniqueArray<Ref<Sprite>> headhints;
    UniqueArray<Ref<Sprite>> crosses;  // where the player has clicked
    UniqueArray<Ref<IndexedSprite>> scrollbars;
    UniqueArray<Ref<IndexedSprite>> nameIcons;
    UniqueArray<Ref<SoftwareIndexedSprite>> floorShadows;  // only in HD

    static const int TOTAL;
    void init(Js5& archive);     // finds them
    int getReady(Js5& archive);  // how many of the total have come; asks for the others
    void load(Js5& archive);
    void clear();
};

} // namespace rt4

#endif
