#ifndef RT4_ROOFS_H
#define RT4_ROOFS_H

#include <cstdint>
#include <vector>

#include "core/Grid.h"

namespace rt4 {

class Client;

// Finds the roofs that are in the way, which aren't drawn: every roof above the player's level, or,
// with "remove roofs selectively", those over the player and between them and the camera.
class Roofs {
    Client& client_;


public:
    explicit Roofs(Client& client) : client_(client) {}

    static const int NONE = -1000000;

    // Roofs left out: walls and floors in there hide nothing.
    struct Group {
        int minX, maxX, minY, maxY;  // in 128ths of a tile
        int maxHeight;               // NONE if there is no roof; going down
    };
    std::vector<Group> groups;

    bool neverRemove = false;
    LevelGrids<int8_t> marks;  // of each tile; empty if no roof is left out

    void reset();   // for another map, level or setting
    void update();  // every frame, from where the camera is
    bool isLeftOut(int level, int x, int y);
};

} // namespace rt4

#endif
