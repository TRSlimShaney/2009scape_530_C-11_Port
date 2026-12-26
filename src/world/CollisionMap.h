#ifndef RT4_COLLISIONMAP_H
#define RT4_COLLISIONMAP_H

#include "core/Array.h"
#include "core/Object.h"

namespace rt4 {

// What stands in the way on each tile of a level of the map
class CollisionMap : public Object {
public:
    // The sides and corners, clockwise. A wall there has the flag 1 << side, and one that also stops
    // arrows and spells 512 << side too.
    enum Side { NORTH_WEST, NORTH, NORTH_EAST, EAST, SOUTH_EAST, SOUTH, SOUTH_WEST, WEST };
    enum Flag {
        SCENERY = 0x100,
        ANY_WALL = 0xFF,
        PROJECTILES_SCENERY = 0x20000,
        GROUND_DECOR = 0x40000,
        FLOOR = 0x200000,  // water and the like
        UNKNOWN = 0x1000000,  // there is no map here
        BLOCKED = SCENERY | GROUND_DECOR | 0x80000 | FLOOR | UNKNOWN  // for anyone who comes from anywhere
    };

    // The flags that stop someone who is about to be on a tile. Someone big is on several, and there can't be
    // a wall between those either, so then it depends on where in their square the tile is.
    enum Entering {
        FROM_NORTH = BLOCKED | 1 << NORTH,
        FROM_EAST = BLOCKED | 1 << EAST,
        FROM_SOUTH = BLOCKED | 1 << SOUTH,
        FROM_WEST = BLOCKED | 1 << WEST,
        SOUTH_WEST_TILE = FROM_NORTH | FROM_EAST | 1 << NORTH_EAST,
        NORTH_WEST_TILE = FROM_SOUTH | FROM_EAST | 1 << SOUTH_EAST,
        SOUTH_EAST_TILE = FROM_NORTH | FROM_WEST | 1 << NORTH_WEST,
        NORTH_EAST_TILE = FROM_SOUTH | FROM_WEST | 1 << SOUTH_WEST,
        WEST_TILE = SOUTH_WEST_TILE | NORTH_WEST_TILE,
        EAST_TILE = SOUTH_EAST_TILE | NORTH_EAST_TILE,
        SOUTH_TILE = SOUTH_WEST_TILE | SOUTH_EAST_TILE,
        NORTH_TILE = NORTH_WEST_TILE | NORTH_EAST_TILE
    };

    // Something to walk up to
    struct Target {
        int x, y;
        int width, length;  // of scenery, or 0
        int closedSides;    // 1, 2, 4, 8: it can't be used from the north, east, south, west
        int shape, angle;   // of a wall or something on one, or shape is -1
    };

    Array<Array<int>> flags;  // by x and y

    CollisionMap(int width, int length);
    void clear();

    // The shape is Loc's: 0 is along one side, 1 and 3 are at a corner, 2 is along two sides.
    void setWall(int x, int y, int shape, int angle, bool stopsProjectiles, bool present);
    void setScenery(int x, int y, int width, int length, bool stopsProjectiles, bool present);

    // Whether someone of this size, whose south-west tile is x, y, can use it from there
    bool reaches(int x, int y, int size, const Target& target) const;
    // Whether nothing is in the way on a straight line
    bool isClearLine(int fromX, int fromY, int toX, int toY) const;

private:
    int width_, length_;

    static int flagOf(int side) { return 1 << (side & 7); }
    bool isFree(int x, int y, int mask) const { return (flags[x][y] & mask) == 0; }
    void set(int x, int y, int mask, bool present);
    bool reachesWall(int x, int y, int size, const Target& target) const;
    bool reachesArea(int x, int y, int size, const Target& target) const;
};

} // namespace rt4

#endif
