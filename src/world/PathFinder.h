#ifndef RT4_PATHFINDER_H
#define RT4_PATHFINDER_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "world/CollisionMap.h"

namespace rt4 {

class Client;

// Finds the way for the player, and tells the server
class PathFinder {
    Client& client_;


public:
    explicit PathFinder(Client& client);

    enum Reason { CLICK, MINIMAP_CLICK, USE };  // what the server is told
    struct Turn {
        int x, y;
    };

    UniqueArray<Owned<CollisionMap>> collisionMaps = UniqueArray<Owned<CollisionMap>>(4);  // of each level
    std::vector<Turn> path;  // the last one found: where it ends, and then each turn back to the start
    bool endsNearby = false;         // it doesn't go all the way

    // These return false when there is no way, or nothing nearer than where the player is.
    bool walkTo(int x, int y, Reason reason);
    bool walkToOrNear(int x, int y, Reason reason);
    bool walkNextTo(int x, int y);  // or there; to use what is on that tile
    bool walkToLoc(int64_t key, int x, int y);
    // For a thing on the ground: there, or else next to it
    void walkToOrNextTo(int x, int y);

private:
    bool walk(const CollisionMap::Target& target, bool orNear, Reason reason);
};

} // namespace rt4

#endif
