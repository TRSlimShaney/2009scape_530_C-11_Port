#ifndef RT4_ROOFS_H
#define RT4_ROOFS_H

#include <cstdint>
#include <vector>

#include "core/Array.h"

namespace rt4 {

// Finds the roofs that are in the way, which aren't drawn: every roof above the player's level, or,
// with "remove roofs selectively", those over the player and between them and the camera.
class Roofs {
public:
    static const int NONE = -1000000;

    // Roofs left out: walls and floors in there hide nothing.
    struct Group {
        int minX, maxX, minY, maxY;  // in 128ths of a tile
        int maxHeight;               // NONE if there is no roof; going down
    };
    static std::vector<Group> groups;

    static bool neverRemove;
    static Array<Array<Array<int8_t>>> marks;  // of each tile; null if no roof is left out

    static void reset();   // for another map, level or setting
    static void update();  // every frame, from where the camera is
    static bool isLeftOut(int level, int x, int y);
};

} // namespace rt4

#endif
