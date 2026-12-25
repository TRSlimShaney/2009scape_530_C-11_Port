#ifndef RT4_COLORUTILS_H
#define RT4_COLORUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class ColorUtils : public jvm::JObject {
public:
    static jvm::JArray<float> rgbaBuffer;

    ColorUtils();
    virtual ~ColorUtils();

    static int rgbToHsl(int rgb);
    static jvm::JArray<float> getRgbFloat(int color);
    static int multiplyLightnessSafe(int multiplier, int hsl);
    static int multiplyLightnessGrayscale(int hsl, int lightness);
    static int clampLightness(int lightness);
    static int multiplyLightness(int a, int b);
    static int multiplyLightness2(int a, int b);
    static int multiplyLightness3(int a, int b);
    static int packHsl(int lightness, int saturation, int hue);

    static void clinit();
};

} // namespace rt4

#endif
