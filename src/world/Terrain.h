#ifndef RT4_TERRAIN_H
#define RT4_TERRAIN_H

#include <cstdint>
#include <memory>
#include <vector>

#include "core/Array.h"

namespace rt4 {

class Client;
class Buffer;

// The ground of one level as the map has it
struct GroundLevel {
    enum { SIZE = 104 };
    // What it is made of: a FluType below and a FloType on top, one higher than their ids. 0 is nothing.
    uint8_t underlay[SIZE][SIZE], overlay[SIZE][SIZE];
    uint8_t shape[SIZE][SIZE];     // which part of the tile the overlay covers; 0 is all of it
    uint8_t rotation[SIZE][SIZE];  // of that, in quarters

    // At the tiles' corners
    int8_t shadow[SIZE + 1][SIZE + 1];
    enum Hides { WEST_WALL = 1, SOUTH_WALL = 2, FLOOR = 4 };
    uint8_t hides[SIZE + 1][SIZE + 1];  // what of a tile nothing can be seen through
};

// An 8x8 part of a region, for a map that is put together from those
struct MapPart {
    int level, x, y;  // in the region
    int rotation;     // in quarters, clockwise
    int toLevel, toX, toY;

    bool contains(int atLevel, int atX, int atY) const { return atLevel == level && atX >= x && atX < x + 8 && atY >= y && atY < y + 8; }
};

// Loads the ground of a map: reads it, then has objects put on it (MapLocs), then makes what is drawn.
class Terrain {
    Client& client_;

public:
    Terrain(Client& client, bool underwater);

    const bool underwater;
    std::vector<std::unique_ptr<GroundLevel>> levels;  // each on its own: a console seldom has room for all in one piece

    // From a file with a region of 64x64 tiles, that goes to x, y
    void read(const Array<int8_t>& data, int x, int y);
    void readChunk(const Array<int8_t>& data, const MapPart& chunk);
    void setEmpty(int level, int x, int y, int size);  // where there is no file
    void build();

private:
    void readTile(Buffer& buffer, int level, int x, int y, int rotation, int noiseX, int noiseY);
    void buildLevel(int level);
    void addOccluders();
};

} // namespace rt4

#endif
