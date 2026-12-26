// A click on the ground: the next frame that is drawn finds which tile is there.
#ifndef RT4_WORLD_TILEPICK_H
#define RT4_WORLD_TILEPICK_H

namespace rt4 {

class TilePick {
public:
    enum Use { WALK, USE_SELECTION, FACE };  // on it, to it

    static bool isPending;
    static int plane;
    static int x, y;  // on the screen, from the center of the view

    static void start(int x, int y, Use use);
    static void found(int tileX, int tileY);
    static void stop();    // looking for it
    static void update();  // every cycle: does it if it was found
};

} // namespace rt4

#endif
