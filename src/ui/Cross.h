#ifndef RT4_CROSS_H
#define RT4_CROSS_H

namespace rt4 {

// Shown for a moment where the user clicked
class Cross {
public:
    static int type;  // 0: none, 1: yellow, to walk, 2: red, to do something
    static int milliseconds;
    static int x, y;

    static void draw();
};

} // namespace rt4

#endif
