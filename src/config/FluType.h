#ifndef RT4_FLUTYPE_H
#define RT4_FLUTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;

class FluType : public ConfigType {
public:
    int saturation{};
    int weightedHue{};
    int lightness{};
    int chroma{};
    int color = 0;
    int texture = -1;
    int textureScale = 128;
    bool blockShadow = true;

    void rgbToHsl(int rgb);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
