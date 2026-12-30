// Not in the original: the left stick's other mode. It glides a marker over the ground, with the camera following that
// instead of the player, who stays where they are and does what is chosen at the marker.
#ifndef RT4_PADSKY_H
#define RT4_PADSKY_H

#include <memory>


namespace rt4 {

class Client;

class PadSky {
    Client& client_;

public:
    explicit PadSky(Client& client);
    ~PadSky();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadSky.cpp knows

    bool on();     // the mode is, and a controller is in use
    bool away();   // and the marker isn't just with the player
    void toggle();
    void frame(double seconds, bool stick);  // stick: whether it is the marker's now
    void comeBack();
    void moveTo(int xFine, int yFine);
    // Where the camera looks, and the marker is: in fine units, 128 to a tile. The player's when it isn't away.
    int x();
    int y();
    // Something was just done there: the game's mark for a click is shown at the marker, whatever the camera does.
    // Not where it is done, which is the middle of a tile or of a thing.
    void markPress();
    void draw(int left, int top, int width, int height, bool target);

    // How far to go in some seconds, in tiles, for how far the stick is pushed; near: over something to use.
    static double glide(double push, bool near, double seconds);
};

} // namespace rt4

#endif
