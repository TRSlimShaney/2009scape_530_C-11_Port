#ifndef RT4_TILE_H
#define RT4_TILE_H

#include <cstdint>
#include <new>

#include "core/Object.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "world/Entity.h"
#include "world/GroundTile.h"
#include "world/MapMemory.h"

namespace rt4 {

// The sides and corners of a tile. A thing on it has a set of them.
enum Side {
    WEST = 1, NORTH = 2, EAST = 4, SOUTH = 8,
    NORTH_WEST = 16, NORTH_EAST = 32, SOUTH_EAST = 64, SOUTH_WEST = 128,
};

// What stands on a tile. xFine and yFine are its place on the map in 128ths of a tile, zFine is its
// height, going down. The key says what it is, for the mouse; 0 is nothing.

struct Wall : InMapMemory {
    Ref<Entity> primary, secondary;       // the second is for a corner of two walls
    int16_t primaryFlags = 0, secondaryFlags = 0;  // the Side of each
    int xFine = 0, yFine = 0, zFine = 0;
    int64_t key = 0;
};

struct WallDecor : InMapMemory {
    static const int DIAGONAL = 256;

    Ref<Entity> primary, secondary;  // the second is seen from behind a diagonal wall
    int16_t flags = 0;     // the Side of the wall, or DIAGONAL
    int16_t rotation = 0;  // of a diagonal one
    int xFine = 0, yFine = 0, zFine = 0;
    int16_t xOffset = 0, yOffset = 0;  // away from the wall
    int64_t key = 0;
};

struct GroundDecor : InMapMemory {
    Ref<Entity> entity;
    int xFine = 0, yFine = 0, zFine = 0;
    int64_t key = 0;
    bool flat = false;  // drawn as part of the ground
};

// Items on the ground; the three most valuable are shown.
struct ObjStackEntity : InMapMemory {
    Ref<Entity> primary, secondary, tertiary;
    int xFine = 0, yFine = 0, zFine = 0;
    int heightOffset = 0;  // of the table they lie on
    int64_t key = 0;
};

// Things that take up one tile or more: objects, people, projectiles
struct Scenery : Object, InMapMemory {
    int16_t orientation = 0;
    int8_t level = 0;
    Ref<Entity> entity;
    int16_t xMin = 0, xMax = 0, yMin = 0, yMax = 0;  // the tiles, with the last one
    int xFine = 0, yFine = 0, zFine = 0;
    int drawCycle = 0;  // when it was last drawn
    int64_t key = 0;

    bool isLoc() const { return (key >> 29 & 3) == 2; }  // and not somebody passing by
};

class Tile : public InMapMemory {
public:
    static const int MAX_SCENERY = 5;

    // Most tiles that have any have one. There is room for that, or for as many as there can be once there were more.
    class SceneryList {
    public:
        SceneryList() {}
        ~SceneryList() { release(); }
        SceneryList(const SceneryList&) = delete;
        SceneryList& operator=(const SceneryList&) = delete;

        void makeRoom(int count) {
            if (count <= room()) return;
            const int larger = count == 1 ? 1 : MAX_SCENERY;
            Ref<Scenery>* const made = static_cast<Ref<Scenery>*>(MapMemory::take(larger * sizeof(Ref<Scenery>)));
            for (int i = 0; i < larger; i++) new (made + i) Ref<Scenery>(i < room() ? things()[i] : Ref<Scenery>());
            release();
            place_ = reinterpret_cast<uintptr_t>(made) | (larger == 1 ? 0 : LARGE);
        }
        Ref<Scenery>& operator[](int index) const { checkIndex(index, room()); return things()[index]; }

    private:
        enum : uintptr_t { LARGE = 1 };  // in the lowest bit of the address, which is always 0
        uintptr_t place_ = 0;

        int room() const { return place_ == 0 ? 0 : (place_ & LARGE) != 0 ? +MAX_SCENERY : 1; }
        Ref<Scenery>* things() const { return reinterpret_cast<Ref<Scenery>*>(place_ & ~(uintptr_t)LARGE); }
        void release() {
            const int count = room();
            for (int i = 0; i < count; i++) things()[i].~Ref<Scenery>();
            if (count > 0) MapMemory::give(things(), count * sizeof(Ref<Scenery>));
            place_ = 0;
        }
    };

    struct Extras : InMapMemory {  // that few have
        Owned<WallDecor> wallDecor;
        Owned<GroundDecor> groundDecor;
        Owned<ObjStackEntity> objStack;
        Owned<Tile> underBridge;
    };

    Tile(int level, int x, int y) : x((uint8_t)x), y((uint8_t)y), level((int8_t)level), drawLevel((int8_t)level) {}

    // Small numbers: there are more than ten thousand tiles.
    uint8_t x, y;
    int8_t level;      // of its ground
    int8_t drawLevel;  // where it is kept: what is on a bridge is a level lower

    uint8_t sceneryLen = 0;
    uint8_t scenerySides[MAX_SCENERY] = {};  // on which each goes on to the next tile
    uint8_t allScenerySides = 0;

    // For SceneRenderer, in this frame. A tile has a first part (ground, walls at the back), its scenery
    // and a last part (walls at the front).
    bool sceneryPending = false;
    uint8_t lateSides = 0;            // on which walls are at the front
    // Of the sides that a wall across a corner touches: scenery behind it goes on over some, scenery before it
    // over the others.
    uint8_t sidesBehind = 0, sidesBefore = 0;

    GroundTile::Owner ground;
    Owned<Wall> wall;
    SceneryList scenery;
    // Or null
    WallDecor* wallDecor() const { return extras_ == nullptr ? nullptr : extras_->wallDecor.get(); }
    GroundDecor* groundDecor() const { return extras_ == nullptr ? nullptr : extras_->groundDecor.get(); }
    ObjStackEntity* objStack() const { return extras_ == nullptr ? nullptr : extras_->objStack.get(); }
    Tile* underBridge() const { return extras_ == nullptr ? nullptr : extras_->underBridge.get(); }
    Extras& extras() {  // to change them
        if (extras_ == nullptr) extras_ = makeOwned<Extras>();
        return *extras_;
    }

private:
    Owned<Extras> extras_;
};

} // namespace rt4

#endif
