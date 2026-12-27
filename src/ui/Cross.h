#ifndef RT4_CROSS_H
#define RT4_CROSS_H

namespace rt4 {

// Shown for a moment where the user clicked
class Cross {
public:
    enum Type { NONE, WALK, ACT };  // yellow, and red
    int type = 0;
    int milliseconds = 0;
    int x = 0, y = 0;

    void show(Type newType);
    void update();
    void draw();
};

} // namespace rt4

#endif
