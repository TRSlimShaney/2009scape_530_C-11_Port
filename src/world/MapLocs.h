#ifndef RT4_MAPLOCS_H
#define RT4_MAPLOCS_H

#include <cstdint>

#include "core/Array.h"

namespace rt4 {

class LocType;

// The tiles an object takes up, and the ground there
struct LocSite {
    int width, length;  // as it is turned
    int fineX, fineY;   // its middle, in 128ths of a tile
    int height;         // of the ground at the middle, going down
    int aboveGround;    // how far that is below the ground of level 0; less than 0 is higher up
    Array<Array<int>> heights, heightsAbove;  // of its level's ground and the next one's; that can be null

    // rotation: in quarters
    LocSite(const LocType& type, int level, int x, int y, int rotation);
};

// Puts objects ("locs": walls, trees, doors) on the map, changes them and takes them away
class MapLocs {
public:
    // A tile has one of each.
    enum Layer { WALL, WALL_DECOR, SCENERY, GROUND_DECOR };
    static int layerOf(int shape);

    // From a file with a region of 64x64 tiles
    static void load(const Array<int8_t>& data, int regionX, int regionY, bool underwater);
    // An 8x8 part of a region, for a map that is put together from those
    struct Chunk {
        int level, x, y;  // in the region
        int rotation;     // in quarters, clockwise
        int toLevel, toX, toY;
    };
    static void loadChunk(const Array<int8_t>& data, const Chunk& chunk, bool underwater);

    // What is there goes away; an id of -1 leaves it empty.
    static void replace(int level, int layer, int x, int y, int id, int shape, int rotation);
    static void animate(int level, int layer, int x, int y, int shape, int rotation, int seqId);  // -1 stops it
};

} // namespace rt4

#endif
