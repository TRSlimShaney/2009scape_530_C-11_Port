#ifndef RT4_CROSS_H
#define RT4_CROSS_H

namespace rt4 {

// Shown for a moment where the user clicked
class Cross {
public:
    enum Type { NONE, WALK, ACT };  // yellow, and red
    static int type;
    static int milliseconds;
    static int x, y;

    static void show(Type newType);
    static void update();
    static void draw();
};

} // namespace rt4

#endif
