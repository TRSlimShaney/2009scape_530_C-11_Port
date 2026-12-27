#ifndef RT4_GAMELOOP_H
#define RT4_GAMELOOP_H

#include <memory>

namespace rt4 {

// What happens while the player is in the world
class GameLoop {
public:
    GameLoop();
    ~GameLoop();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only GameLoop.cpp knows

    int undrawnCycles = 0;    // since the last frame
    bool isCameraMoved = true;   // the server hasn't been told yet

    void reset();   // for a new player
    void update();  // one cycle: a 50th of a second
    void draw();    // the interfaces, with the world in them; also those of the login screen
};

} // namespace rt4

#endif
