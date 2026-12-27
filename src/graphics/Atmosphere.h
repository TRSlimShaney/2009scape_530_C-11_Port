#ifndef RT4_ATMOSPHERE_H
#define RT4_ATMOSPHERE_H

#include <memory>

#include "world/Environment.h"

namespace rt4 {

class Client;

// The sun, the light from everywhere and the fog as OpenGL has them. They fade from one part of the
// map's environment to the next one's.
class Atmosphere {
    Client& client_;

public:
    explicit Atmosphere(Client& client);
    ~Atmosphere();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Atmosphere.cpp knows

    Environment ordinary;  // where the map has none of its own

    Environment environments[13][13];  // by x and y, for each 8 by 8 tiles

    // As they are now. The light's direction is lightX, lightZ to 256 up.
    float lightPosition[4]{};
    int lightX = 0, lightZ = 0;
    int lightColor = -1;
    float ambient = 0.0f, sunlight = -1.0f;

    void setup();  // for a new OpenGL context
    void useDefault(int brightness);
    void clearEnvironments();

    // Moves on to the environment at chunkX, chunkY; returns the color of the fog.
    int update(int delta, int chunkX, int chunkY, int brightness);
    void finishFade();  // the next update doesn't fade
    void setLightPosition(int chunkX, int chunkY);  // before the first update

    void setFogColor(const float* rgba);  // for a while
    void resetFogColor();

private:
    void setLight(int color, float ambient, float sunlight, float backlight);
    void setFog(int color, int depth);
    void aimLight(int x, int y, int z);
    void applyLightPosition();
};

} // namespace rt4

#endif
