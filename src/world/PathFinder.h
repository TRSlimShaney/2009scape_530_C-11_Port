#ifndef RT4_PATHFINDER_H
#define RT4_PATHFINDER_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "world/CollisionMap.h"

namespace rt4 {

// Finds the way for the player, and tells the server
class PathFinder {
public:
    enum Reason { CLICK, MINIMAP_CLICK, USE };  // what the server is told
    struct Turn {
        int x, y;
    };

    static UniqueArray<Owned<CollisionMap>> collisionMaps;  // of each level
    static std::vector<Turn> path;  // the last one found: where it ends, and then each turn back to the start
    static bool endsNearby;         // it doesn't go all the way

    // These return false when there is no way, or nothing nearer than where the player is.
    static bool walkTo(int x, int y, Reason reason);
    static bool walkToOrNear(int x, int y, Reason reason);
    static bool walkNextTo(int x, int y);  // or there; to use what is on that tile
    static bool walkToLoc(int64_t key, int x, int y);
    // For a thing on the ground: there, or else next to it
    static void walkToOrNextTo(int x, int y);

private:
    static bool walk(const CollisionMap::Target& target, bool orNear, Reason reason);
};

} // namespace rt4

#endif
