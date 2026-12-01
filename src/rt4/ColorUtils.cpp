// rt4/ColorUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ColorUtils.h"

#include "rt4/FogManager.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ColorUtils ------------------------------------------------------------

jvm::JArray<jfloat> ColorUtils::rgbaBuffer;

ColorUtils::ColorUtils() {
}

ColorUtils::~ColorUtils() {
}

// client!ib.a (II)I
jint ColorUtils::rgbToHsl(jint rgb) {
    jdouble r = (jdouble)((rgb >> 16) & 0xFF) / 256.0;
    jdouble g = (jdouble)((rgb >> 8) & 0xFF) / 256.0;
    jdouble hue = 0.0;
    jdouble b = (jdouble)(rgb & 0xFF) / 256.0;
    jdouble min_ = r;
    jdouble saturation = (jdouble)0;
    jdouble max_ = r;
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
    jdouble lightness = (min_ + max_) / 2.0;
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
    jint sat = jvm::d2i((saturation * 256.0));
    jint light = jvm::d2i((lightness * 256.0));
    hue /= 6.0;
    if (light < 0) {
        light = 0;
    } else if (light > 255) {
        light = 255;
    }
    jint h = jvm::d2i((hue * 256.0));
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

// client!pf.a (II)[F
jvm::JArray<jfloat> ColorUtils::getRgbFloat(jint color) {
    jfloat totalLight = [&]() -> jfloat { jfloat seq1 = FogManager::getLightingModelAmbient(); return seq1 + FogManager::getLight0Diffuse(); }();
    jint lightColor = FogManager::getLightColor();
    jfloat scale = 0.58823526f;
    ColorUtils::rgbaBuffer[3] = 1.0f;
    jfloat lightR = (jfloat)((lightColor >> 16) & 0xFF) / 255.0f;
    jfloat lightG = (jfloat)((lightColor >> 8) & 0xFF) / 255.0f;
    ColorUtils::rgbaBuffer[1] = totalLight * (jfloat)((color >> 8) & 0xFF) / 255.0f * lightG * scale;
    ColorUtils::rgbaBuffer[0] = totalLight * scale * lightR * ((jfloat)((color >> 16) & 0xFF) / 255.0f);
    jfloat lightB = (jfloat)(lightColor & 0xFF) / 255.0f;
    ColorUtils::rgbaBuffer[2] = (jfloat)(color & 0xFF) / 255.0f * lightB * scale * totalLight;
    return ColorUtils::rgbaBuffer;
}

// client!gn.a (IZI)I
jint ColorUtils::multiplyLightnessSafe(jint multiplier, jint hsl) {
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

// client!sj.a (BII)I
jint ColorUtils::multiplyLightnessGrayscale(jint hsl, jint lightness) {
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

// client!w.f (I)I
jint ColorUtils::clampLightness(jint lightness) {
    if (lightness < 2) {
        lightness = 2;
    } else if (lightness > 126) {
        lightness = 126;
    }
    return lightness;
}

// client!hf.a (II)I
jint ColorUtils::multiplyLightness(jint a, jint b) {
    b = (b * (a & 0x7F)) >> 7;
    if (b < 2) {
        b = 2;
    } else if (b > 126) {
        b = 126;
    }
    return (a & 0xFF80) + b;
}

// client!w.a (II)I
jint ColorUtils::multiplyLightness2(jint a, jint b) {
    b = (b * (a & 0x7F)) >> 7;
    if (b < 2) {
        b = 2;
    } else if (b > 126) {
        b = 126;
    }
    return (a & 0xFF80) + b;
}

// client!ri.a (II)I
jint ColorUtils::multiplyLightness3(jint a, jint b) {
    b = (b * (a & 0x7F)) >> 7;
    if (b < 2) {
        b = 2;
    } else if (b > 126) {
        b = 126;
    }
    return (a & 0xFF80) + b;
}

// client!ed.a (IIII)I
jint ColorUtils::packHsl(jint lightness, jint saturation, jint hue) {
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
    rgbaBuffer = jvm::JArray<jfloat>(4);
}


} // namespace rt4
