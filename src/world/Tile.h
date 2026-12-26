#ifndef RT4_TILE_H
#define RT4_TILE_H

#include <cstdint>

#include "core/Node.h"
#include "core/Object.h"
#include "world/Entity.h"
#include "world/GroundTile.h"

namespace rt4 {

// The sides and corners of a tile. A thing on it has a set of them.
enum Side {
    WEST = 1, NORTH = 2, EAST = 4, SOUTH = 8,
    NORTH_WEST = 16, NORTH_EAST = 32, SOUTH_EAST = 64, SOUTH_WEST = 128,
};

// What stands on a tile. xFine and yFine are its place on the map in 128ths of a tile, zFine is its
// height, going down. The key says what it is, for the mouse; 0 is nothing.

struct Wall : Object {
    Ref<Entity> primary, secondary;       // the second is for a corner of two walls
    int primaryFlags = 0, secondaryFlags = 0;  // the Side of each
    int xFine = 0, yFine = 0, zFine = 0;
    int64_t key = 0;
};

struct WallDecor : Object {
    static const int DIAGONAL = 256;

    Ref<Entity> primary, secondary;  // the second is seen from behind a diagonal wall
    int flags = 0;     // the Side of the wall, or DIAGONAL
    int rotation = 0;  // of a diagonal one
    int xFine = 0, yFine = 0, zFine = 0;
    int xOffset = 0, yOffset = 0;  // away from the wall
    int64_t key = 0;
};

struct GroundDecor : Object {
    Ref<Entity> entity;
    int xFine = 0, yFine = 0, zFine = 0;
    int64_t key = 0;
    bool flat = false;  // drawn as part of the ground
};

// Items on the ground; the three most valuable are shown.
struct ObjStackEntity : Object {
    Ref<Entity> primary, secondary, tertiary;
    int xFine = 0, yFine = 0, zFine = 0;
    int heightOffset = 0;  // of the table they lie on
    int64_t key = 0;
};

// Things that take up one tile or more: objects, people, projectiles
struct Scenery : Object {
    Ref<Entity> entity;
    int level = 0;
    int xMin = 0, xMax = 0, yMin = 0, yMax = 0;  // the tiles, with the last one
    int xFine = 0, yFine = 0, zFine = 0;
    int orientation = 0;
    int drawCycle = 0;  // when it was last drawn
    int64_t key = 0;

    bool isLoc() const { return (key >> 29 & 3) == 2; }  // and not somebody passing by
};

class Tile : public Node {
public:
    static const int MAX_SCENERY = 5;

    Tile(int level, int x, int y) : x(x), y(y), level(level), drawLevel(level) {}

    int x, y;
    int level;      // of its ground
    int drawLevel;  // where it is kept: what is on a bridge is a level lower

    Ref<GroundTile> ground;
    Ref<Wall> wall;
    Ref<WallDecor> wallDecor;
    Ref<GroundDecor> groundDecor;
    Ref<ObjStackEntity> objStack;
    Ref<Tile> underBridge;
    Ref<Scenery> scenery[MAX_SCENERY];
    int sceneryLen = 0;
    int scenerySides[MAX_SCENERY] = {};  // on which each goes on to the next tile
    int allScenerySides = 0;

    // For SceneRenderer, in this frame. A tile has a first part (ground, walls at the back), its scenery
    // and a last part (walls at the front).
    bool visible = false;         // it can be seen, and the first part has yet to be drawn
    bool isPending = false;       // the last part has yet to be drawn
    bool sceneryPending = false;
    int lateSides = 0;            // on which walls are at the front
    // A wall across a corner stands between the scenery of the tile. While it has yet to be drawn,
    // cornerSides has the sides it touches; of these, scenery behind it goes on over sidesBehind and
    // scenery before it over sidesBefore.
    int cornerSides = 0, sidesBehind = 0, sidesBefore = 0;
};

} // namespace rt4

#endif
