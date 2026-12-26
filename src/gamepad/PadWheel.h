// Not in the original: the side tabs as a wheel, while LT is held. The left stick points at one, letting go opens it.
#ifndef RT4_PADWHEEL_H
#define RT4_PADWHEEL_H

namespace rt4 {

class PadWheel {
public:
    static bool active();
    static void open();
    static void cancel();
    static void frame();
    static void draw();
    static int pick(double x, double y, int count);  // clockwise from the top; -1 with the stick let go
};

} // namespace rt4

#endif
