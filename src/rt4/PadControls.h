// Not in Java: playing with a game controller (platform/Gamepad.h). GAMEPAD_PLAN.md has the whole design
// and what is done of it.
#ifndef RT4_PADCONTROLS_H
#define RT4_PADCONTROLS_H

namespace rt4 {

class PadControls {
public:
    // The game's thread, before each frame. seconds: since the last one.
    static void frame(double seconds);
};

} // namespace rt4

#endif
