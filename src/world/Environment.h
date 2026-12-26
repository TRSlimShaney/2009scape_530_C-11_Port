#ifndef RT4_ENVIRONMENT_H
#define RT4_ENVIRONMENT_H

namespace rt4 {

class Buffer;

// The light and the fog in a part of the map. Without data from the map it is ordinary daylight.
struct Environment {
    static int defaultLightColor, defaultFogColor;  // they depend on the game

    int lightColor = defaultLightColor;
    float ambient = 1.1523438f;    // light from everywhere
    float sunlight = 0.69921875f;  // from the light's direction
    float backlight = 1.2f;        // what is taken away of it from the other side
    int lightX = -50, lightY = -60, lightZ = -50;
    int fogColor = defaultFogColor;
    int fogDepth = 0;  // how much closer than usual the fog starts

    Environment() {}
    explicit Environment(Buffer& buffer);
};

} // namespace rt4

#endif
