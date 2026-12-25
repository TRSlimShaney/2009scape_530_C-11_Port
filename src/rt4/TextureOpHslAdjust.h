#ifndef RT4_TEXTUREOPHSLADJUST_H
#define RT4_TEXTUREOPHSLADJUST_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpHslAdjust : public TextureOp {
public:
    int green{};
    int hue{};
    int blue{};
    int red{};
    int lightness{};
    int saturation{};
    int hueShift = 0;
    int lightnessShift = 0;
    int saturationShift = 0;

    TextureOpHslAdjust();
    virtual ~TextureOpHslAdjust();

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    void hslToRgb(int l, int s, int h);
    void rgbToHsl(int r, int g, int b);
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
