#ifndef RT4_PADWALK_H
#define RT4_PADWALK_H

#include <memory>
#include <functional>

#include "core/Array.h"
#include "core/Grid.h"

namespace rt4 {

class Client;

// Not in the original: walking with the left stick, which also opens the doors in the way if it is to (PadSettings::opensDoors).
class PadWalk {
    Client& client_;

public:
    explicit PadWalk(Client& client);
    ~PadWalk();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadWalk.cpp knows

    void frame(double seconds);
    void stop();  // it is used for something else now

    // Where the stick leads on the map, east and north positive, with the camera turned by yaw (2048 to a
    // turn, 0 facing north and more to the west).
    static void onMap(double stickX, double stickY, double yaw, double& east, double& north);
    // The tile to walk to from x, y in that direction: up to so many steps straight there, along the walls in
    // the way, and never round them. x, y itself when it is blocked. flags: CollisionMap's.
    // door: whether there is one, closed, between a tile and the next that way. It stops there instead.
    static void aim(const Grid<int>& flags, double east, double north, int steps, int& x, int& y,
                    const std::function<bool(int, int, int, int)>& door = nullptr);
};

} // namespace rt4

#endif
