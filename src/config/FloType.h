#ifndef RT4_FLOTYPE_H
#define RT4_FLOTYPE_H

#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class FloType : public ConfigType {
public:
    bool isWater = false;  // on the world map
    bool blendTexture = false;
    bool castsShadow = true;
    int texture = -1;
    int textureScale = 128;
    int textureBrightness = 8;
    int waterOpacity = 16;
    int secondaryColor = -1;
    bool occludeUnderlay = true;
    int baseColor = 0;
    int waterColor = 1190717;

    static int decodeColor(int color);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
