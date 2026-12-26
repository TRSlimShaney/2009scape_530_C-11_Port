#ifndef RT4_LIGHTS_H
#define RT4_LIGHTS_H

#include <vector>

#include "world/Light.h"

namespace rt4 {

// The lamps of the map, in HD. OpenGL shines with up to four of them on what is being drawn.
class Lights {
public:
    static std::vector<Light> all;

    static void setup();  // in a new OpenGL context
    static void clear();
    static void add(const Light& light);
    static void build();  // after the last one
    static void animate(int cycle, bool isStill);

    static void setCamera(int x, int y, int height);
    // Picks the ones that reach any of these tiles, with the last ones
    static void shineOn(int level, int fromX, int fromY, int toX, int toY);
    static void shineOn(int level, int x, int y) { shineOn(level, x, y, x, y); }
    static void keepThoseAt(int level, int x, int y, int otherX, int otherY);  // those that reach one of the two tiles
    static void turnOff();

    static void drawOnGround();  // where it can be seen
};

} // namespace rt4

#endif
