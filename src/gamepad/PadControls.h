#ifndef RT4_PADCONTROLS_H
#define RT4_PADCONTROLS_H

#include <memory>

namespace rt4 {

class Client;

// Not in the original: playing with a game controller (platform/Gamepad.h). GAMEPAD_PLAN.md has the whole design
// and what is done of it.
class PadControls {
    Client& client_;

public:
    explicit PadControls(Client& client);
    ~PadControls();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadControls.cpp knows

    // The game's thread, before each frame. seconds: since the last one.
    void frame(double seconds);
    // Whether a controller is in use for the world, rather than the mouse, a menu or an interface.
    bool inWorld();
    bool wantsMap();  // the button that shows the minimap is held
    bool playing();  // in the world or in an interface over it

    void hurt(int damage);  // the player was hit: vibrates
    void click(int button);  // as if a mouse button was clicked where the pointer is: 1 left, 2 right
    bool cancelUse();       // of an item or a spell on something; false when there was none

    // Walks to a tile, or as near as one can. False when there is no way.
    bool walkTowards(int x, int y);

    // Holds the pointer over a row of the menu of options, from the top.
    void pointAtOption(int row);
};

} // namespace rt4

#endif
