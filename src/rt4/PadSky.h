// Not in Java: the left stick's other mode. It glides a marker over the ground, with the camera following that
// instead of the player, who stays where they are and does what is chosen at the marker.
#ifndef RT4_PADSKY_H
#define RT4_PADSKY_H

#include "jvm/jvm.h"

namespace rt4 {

class PadSky {
public:
    static bool on();     // the mode is, and a controller is in use
    static bool away();   // and the marker isn't just with the player
    static void toggle();
    static void frame(double seconds, bool stick);  // stick: whether it is the marker's now
    static void comeBack();
    static void moveTo(jint xFine, jint yFine);
    // Where the camera looks, and the marker is: in fine units, 128 to a tile. The player's when it isn't away.
    static jint x();
    static jint y();
    static void draw(jint left, jint top, jint width, jint height, bool target);

    // How far to go in some seconds, in tiles, for how far the stick is pushed; near: over something to use.
    static double glide(double push, bool near, double seconds);
};

} // namespace rt4

#endif
