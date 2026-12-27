// A click on the ground: the next frame that is drawn finds which tile is there.
#ifndef RT4_WORLD_TILEPICK_H
#define RT4_WORLD_TILEPICK_H

#include <memory>

namespace rt4 {

class Client;

class TilePick {
    Client& client_;

public:
    explicit TilePick(Client& client);
    ~TilePick();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only TilePick.cpp knows

    enum Use { WALK, USE_SELECTION, FACE };  // on it, to it

    bool isPending = false;
    int plane = 0;
    int x = 0, y = 0;  // on the screen, from the center of the view

    void start(int x, int y, Use use);
    void found(int tileX, int tileY);
    void stop();    // looking for it
    void update();  // every cycle: does it if it was found
};

} // namespace rt4

#endif
