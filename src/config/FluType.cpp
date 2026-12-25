#include "config/FluType.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void FluType::rgbToHsl(int rgb) {
    double red = (double)((rgb >> 16) & 0xFF) / 256.0;
    double green = (double)((rgb >> 8) & 0xFF) / 256.0;
    double min_ = red;
    double blue = (double)(rgb & 0xFF) / 256.0;
    if (green < red) {
        min_ = green;
    }
    if (blue < min_) {
        min_ = blue;
    }
    double max_ = red;
    double hue = 0.0;
    if (green > red) {
        max_ = green;
    }
    if (blue > max_) {
        max_ = blue;
    }
    double sat = 0.0;
    double lum = (max_ + min_) / 2.0;
    if (min_ != max_) {
        if (lum < 0.5) {
            sat = (max_ - min_) / (max_ + min_);
        }
        if (max_ == red) {
            hue = (green - blue) / (-min_ + max_);
        } else if (green == max_) {
            hue = (blue - red) / (max_ - min_) + 2.0;
        } else if (blue == max_) {
            hue = (red - green) / (-min_ + max_) + 4.0;
        }
        if (lum >= 0.5) {
            sat = (max_ - min_) / ((2.0 - max_) - min_);
        }
    }
    if (lum > 0.5) {
        chroma = truncToInt(sat * (1.0 - lum) * 512.0);
    } else {
        chroma = truncToInt(sat * lum * 512.0);
    }
    if (chroma < 1) {
        chroma = 1;
    }
    saturation = truncToInt(sat * 256.0);
    lightness = truncToInt(lum * 256.0);
    if (lightness < 0) {
        lightness = 0;
    } else if (lightness > 255) {
        lightness = 255;
    }
    hue /= 6.0;
    weightedHue = truncToInt((double)chroma * hue);
    if (saturation < 0) {
        saturation = 0;
    } else if (saturation > 255) {
        saturation = 255;
    }
}

void FluType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        color = buffer.g3();
        rgbToHsl(color);
    } else if (field == 2) {
        texture = buffer.g2();
        if (texture == 65535) {
            texture = -1;
        }
    } else if (field == 3) {
        textureScale = buffer.g2();
    } else if (field == 4) {
        blockShadow = false;
    }
}

} // namespace rt4
