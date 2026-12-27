#ifndef RT4_LIGHTS_H
#define RT4_LIGHTS_H

#include <memory>
#include <vector>

#include "world/Light.h"

namespace rt4 {

class Client;

// The lamps of the map, in HD. OpenGL shines with up to four of them on what is being drawn.
class Lights {
    Client& client_;

public:
    explicit Lights(Client& client);
    ~Lights();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Lights.cpp knows

    std::vector<Light> all;

    void setup();  // in a new OpenGL context
    void clear();
    void add(Light light);
    void build();  // after the last one
    void animate(int cycle, bool isStill);

    void setCamera(int x, int y, int height);
    // Picks the ones that reach any of these tiles, with the last ones
    void shineOn(int level, int fromX, int fromY, int toX, int toY);
    void shineOn(int level, int x, int y) { shineOn(level, x, y, x, y); }
    void keepThoseAt(int level, int x, int y, int otherX, int otherY);  // those that reach one of the two tiles
    void turnOff();

    void drawOnGround();  // where it can be seen
};

} // namespace rt4

#endif
