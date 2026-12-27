#ifndef RT4_GAMELOOP_H
#define RT4_GAMELOOP_H

namespace rt4 {

// What happens while the player is in the world
class GameLoop {
public:
    int undrawnCycles = 0;    // since the last frame
    bool isCameraMoved = true;   // the server hasn't been told yet

    void reset();   // for a new player
    void update();  // one cycle: a 50th of a second
    void draw();    // the interfaces, with the world in them; also those of the login screen
};

} // namespace rt4

#endif
