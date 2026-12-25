#include "rt4/ColorUtils.h"

#include "rt4/FogManager.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<float> ColorUtils::rgbaBuffer;

ColorUtils::ColorUtils() {
}

ColorUtils::~ColorUtils() {
}

int ColorUtils::rgbToHsl(int rgb) {
    double r = (double)((rgb >> 16) & 0xFF) / 256.0;
    double g = (double)((rgb >> 8) & 0xFF) / 256.0;
    double hue = 0.0;
    double b = (double)(rgb & 0xFF) / 256.0;
    double min_ = r;
    double saturation = (double)0;
    double max_ = r;
    if (r > g) {
        min_ = g;
    }
    if (b < min_) {
        min_ = b;
    }
    if (g > r) {
        max_ = g;
    }
    if (b > max_) {
        max_ = b;
    }
    double lightness = (min_ + max_) / 2.0;
    if (min_ != max_) {
        if (lightness < 0.5) {
            saturation = (max_ - min_) / (min_ + max_);
        }
        if (lightness >= 0.5) {
            saturation = (max_ - min_) / (2.0 - max_ - min_);
        }
        if (max_ == r) {
            hue = (g - b) / (max_ - min_);
        } else if (g == max_) {
            hue = (b - r) / (max_ - min_) + 2.0;
        } else if (max_ == b) {
            hue = (r - g) / (-min_ + max_) + 4.0;
        }
    }
    int sat = jvm::d2i((saturation * 256.0));
    int light = jvm::d2i((lightness * 256.0));
    hue /= 6.0;
    if (light < 0) {
        light = 0;
    } else if (light > 255) {
        light = 255;
    }
    int h = jvm::d2i((hue * 256.0));
    if (sat < 0) {
        sat = 0;
    } else if (sat > 255) {
        sat = 255;
    }
    if (light > 243) {
        sat >>= 4;
    } else if (light > 217) {
        sat >>= 3;
    } else if (light > 192) {
        sat >>= 2;
    } else if (light > 179) {
        sat >>= 1;
    }
    return ((h >> 2) << 10) + ((sat >> 5) << 7) + (light >> 1);
}

jvm::JArray<float> ColorUtils::getRgbFloat(int color) {
    float totalLight = [&]() -> float { float seq1 = FogManager::getLightingModelAmbient(); return seq1 + FogManager::getLight0Diffuse(); }();
    int lightColor = FogManager::getLightColor();
    float scale = 0.58823526f;
    rgbaBuffer[3] = 1.0f;
    float lightR = (float)((lightColor >> 16) & 0xFF) / 255.0f;
    float lightG = (float)((lightColor >> 8) & 0xFF) / 255.0f;
    rgbaBuffer[1] = totalLight * (float)((color >> 8) & 0xFF) / 255.0f * lightG * scale;
    rgbaBuffer[0] = totalLight * scale * lightR * ((float)((color >> 16) & 0xFF) / 255.0f);
    float lightB = (float)(lightColor & 0xFF) / 255.0f;
    rgbaBuffer[2] = (float)(color & 0xFF) / 255.0f * lightB * scale * totalLight;
    return rgbaBuffer;
}

int ColorUtils::multiplyLightnessSafe(int multiplier, int hsl) {
    if (hsl == -1) {
        return 12345678;
    }
    multiplier = (multiplier * (hsl & 0x7F)) >> 7;
    if (multiplier < 2) {
        multiplier = 2;
    } else if (multiplier > 126) {
        multiplier = 126;
    }
    return multiplier + (hsl & 0xFF80);
}

int ColorUtils::multiplyLightnessGrayscale(int hsl, int lightness) {
    if (hsl == -2) {
        return 12345678;
    } else if (hsl == -1) {
        if (lightness < 2) {
            lightness = 2;
        } else if (lightness > 126) {
            lightness = 126;
        }
        return lightness;
    } else {
        lightness = ((hsl & 0x7F) * lightness) >> 7;
        if (lightness < 2) {
            lightness = 2;
        } else if (lightness > 126) {
            lightness = 126;
        }
        return (hsl & 0xFF80) + lightness;
    }
}

int ColorUtils::clampLightness(int lightness) {
    if (lightness < 2) {
        lightness = 2;
    } else if (lightness > 126) {
        lightness = 126;
    }
    return lightness;
}

int ColorUtils::multiplyLightness(int a, int b) {
    b = (b * (a & 0x7F)) >> 7;
    if (b < 2) {
        b = 2;
    } else if (b > 126) {
        b = 126;
    }
    return (a & 0xFF80) + b;
}

int ColorUtils::multiplyLightness2(int a, int b) {
    b = (b * (a & 0x7F)) >> 7;
    if (b < 2) {
        b = 2;
    } else if (b > 126) {
        b = 126;
    }
    return (a & 0xFF80) + b;
}

int ColorUtils::multiplyLightness3(int a, int b) {
    b = (b * (a & 0x7F)) >> 7;
    if (b < 2) {
        b = 2;
    } else if (b > 126) {
        b = 126;
    }
    return (a & 0xFF80) + b;
}

int ColorUtils::packHsl(int lightness, int saturation, int hue) {
    if (lightness > 243) {
        saturation >>= 4;
    } else if (lightness > 217) {
        saturation >>= 3;
    } else if (lightness > 192) {
        saturation >>= 2;
    } else if (lightness > 179) {
        saturation >>= 1;
    }
    return (lightness >> 1) + ((saturation >> 5) << 7) + ((hue >> 2) << 10);
}

// static initializers, in Java's textual order
void ColorUtils::clinit() {
    rgbaBuffer = jvm::JArray<float>(4);
}

} // namespace rt4
