#ifndef RT4_PADCONTROLS_H
#define RT4_PADCONTROLS_H

namespace rt4 {

// Not in the original: playing with a game controller (platform/Gamepad.h). GAMEPAD_PLAN.md has the whole design
// and what is done of it.
class PadControls {
public:
    // The game's thread, before each frame. seconds: since the last one.
    static void frame(double seconds);
    // Whether a controller is in use for the world, rather than the mouse, a menu or an interface.
    static bool inWorld();
    static bool playing();  // in the world or in an interface over it

    static void hurt(int damage);  // the player was hit: vibrates
    static void click(int button);  // as if a mouse button was clicked where the pointer is: 1 left, 2 right
    static bool cancelUse();       // of an item or a spell on something; false when there was none

    // Walks to a tile, or as near as one can. False when there is no way.
    static bool walkTowards(int x, int y);

    // Holds the pointer over a row of the menu of options, from the top.
    static void pointAtOption(int row);
};

} // namespace rt4

#endif
