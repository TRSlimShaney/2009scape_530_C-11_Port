#ifndef RT4_TILE_H
#define RT4_TILE_H

#include <cstdint>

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
    int primaryFlags = 0, secondaryFlags = 0;  // the Side of each
    int xFine = 0, yFine = 0, zFine = 0;
    int64_t key = 0;
};

struct WallDecor : InMapMemory {
    static const int DIAGONAL = 256;

    Ref<Entity> primary, secondary;  // the second is seen from behind a diagonal wall
    int flags = 0;     // the Side of the wall, or DIAGONAL
    int rotation = 0;  // of a diagonal one
    int xFine = 0, yFine = 0, zFine = 0;
    int xOffset = 0, yOffset = 0;  // away from the wall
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
    Ref<Entity> entity;
    int level = 0;
    int xMin = 0, xMax = 0, yMin = 0, yMax = 0;  // the tiles, with the last one
    int xFine = 0, yFine = 0, zFine = 0;
    int orientation = 0;
    int drawCycle = 0;  // when it was last drawn
    int64_t key = 0;

    bool isLoc() const { return (key >> 29 & 3) == 2; }  // and not somebody passing by
};

class Tile : public InMapMemory {
public:
    static const int MAX_SCENERY = 5;

    // Room for all of it, once there was any
    class SceneryList {
    public:
        void makeRoom() { if (room_ == nullptr) room_ = makeOwned<Room>(); }
        Ref<Scenery>& operator[](int index) const { checkIndex(index, MAX_SCENERY); return room_->things[index]; }

    private:
        struct Room : InMapMemory { Ref<Scenery> things[MAX_SCENERY]; };
        Owned<Room> room_;
    };

    Tile(int level, int x, int y) : x((int16_t)x), y((int16_t)y), level((int8_t)level), drawLevel((int8_t)level) {}

    // Small numbers: there are more than ten thousand tiles.
    int16_t x, y;
    int8_t level;      // of its ground
    int8_t drawLevel;  // where it is kept: what is on a bridge is a level lower

    GroundTile::Owner ground;
    Owned<Wall> wall;
    Owned<WallDecor> wallDecor;
    Owned<GroundDecor> groundDecor;
    Owned<ObjStackEntity> objStack;
    Owned<Tile> underBridge;
    SceneryList scenery;
    uint8_t sceneryLen = 0;
    uint8_t scenerySides[MAX_SCENERY] = {};  // on which each goes on to the next tile
    uint8_t allScenerySides = 0;

    // For SceneRenderer, in this frame. A tile has a first part (ground, walls at the back), its scenery
    // and a last part (walls at the front).
    bool sceneryPending = false;
    int16_t lateSides = 0;            // on which walls are at the front
    // Of the sides that a wall across a corner touches: scenery behind it goes on over some, scenery before it
    // over the others.
    int16_t sidesBehind = 0, sidesBefore = 0;
};

} // namespace rt4

#endif
