// Not in Java: playing with a game controller (platform/Gamepad.h). GAMEPAD_PLAN.md has the whole design
// and what is done of it.
#ifndef RT4_PADCONTROLS_H
#define RT4_PADCONTROLS_H

#include <functional>
#include "jvm/jvm.h"

namespace rt4 {

class PadControls {
public:
    // The game's thread, before each frame. seconds: since the last one.
    static void frame(double seconds);
    // Whether a controller is in use for the world, rather than the mouse, a menu or an interface.
    static bool inWorld();
    static bool playing();  // in the world or in an interface over it
    // As if a mouse button was clicked where the pointer is: 1 left, 2 right.
    static void hurt(jint damage);  // the player was hit: vibrates
    static void click(int button);
    static bool cancelUse();  // of an item or a spell on something; false when there was none

    // Walks to a tile, or as near as one can. False when there is no way.
    static bool walkTowards(jint x, jint y);

    // Holds the pointer over a row of the menu of options, from the top.
    static void pointAtOption(int row);

    // Where the stick leads on the map, east and north positive, with the camera turned by yaw (2048 to a
    // turn, 0 facing north and more to the west).
    static void onMap(double stickX, double stickY, double yaw, double& east, double& north);
    // The tile to walk to from x, y in that direction: up to so many steps straight there, along the walls in
    // the way, and never round them. x, y itself when it is blocked. flags: CollisionMap's.
    // door: whether there is one, closed, between a tile and the next that way. It stops there instead.
    static void aim(const jvm::JArray<jvm::JArray<jint> >& flags, double east, double north, int steps, jint& x, jint& y,
                    const std::function<bool(jint, jint, int, int)>& door = nullptr);
};

} // namespace rt4

#endif
