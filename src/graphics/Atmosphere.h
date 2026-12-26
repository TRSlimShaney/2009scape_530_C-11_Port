#ifndef RT4_ATMOSPHERE_H
#define RT4_ATMOSPHERE_H

#include "world/Environment.h"

namespace rt4 {

// The sun, the light from everywhere and the fog as OpenGL has them. They fade from one part of the
// map's environment to the next one's.
class Atmosphere {
public:
    static Environment environments[13][13];  // by x and y, for each 8 by 8 tiles

    // As they are now. The light's direction is lightX, lightZ to 256 up.
    static float lightPosition[4];
    static int lightX, lightZ;
    static int lightColor;
    static float ambient, sunlight;

    static void setup();  // for a new OpenGL context
    static void useDefault(int brightness);
    static void clearEnvironments();

    // Moves on to the environment at chunkX, chunkY; returns the color of the fog.
    static int update(int delta, int chunkX, int chunkY, int brightness);
    static void finishFade();  // the next update doesn't fade
    static void setLightPosition(int chunkX, int chunkY);  // before the first update

    static void setFogColor(const float* rgba);  // for a while
    static void resetFogColor();

private:
    static void setLight(int color, float ambient, float sunlight, float backlight);
    static void setFog(int color, int depth);
    static void aimLight(int x, int y, int z);
    static void applyLightPosition();
};

} // namespace rt4

#endif
