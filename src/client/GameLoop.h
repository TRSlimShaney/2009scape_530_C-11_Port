#ifndef RT4_GAMELOOP_H
#define RT4_GAMELOOP_H

namespace rt4 {

// What happens while the player is in the world
class GameLoop {
public:
    static int undrawnCycles;    // since the last frame
    static bool isCameraMoved;   // the server hasn't been told yet

    static void reset();   // for a new player
    static void update();  // one cycle: a 50th of a second
    static void draw();    // the interfaces, with the world in them; also those of the login screen
};

} // namespace rt4

#endif
