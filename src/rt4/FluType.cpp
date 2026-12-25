#include "rt4/FluType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

FluType::FluType() {
}

FluType::~FluType() {
}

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
        chroma = jvm::d2i((sat * (1.0 - lum) * 512.0));
    } else {
        chroma = jvm::d2i((sat * lum * 512.0));
    }
    if (chroma < 1) {
        chroma = 1;
    }
    saturation = jvm::d2i((sat * 256.0));
    lightness = jvm::d2i((lum * 256.0));
    if (lightness < 0) {
        lightness = 0;
    } else if (lightness > 255) {
        lightness = 255;
    }
    hue /= 6.0;
    weightedHue = jvm::d2i(((double)chroma * hue));
    if (saturation < 0) {
        saturation = 0;
    } else if (saturation > 255) {
        saturation = 255;
    }
}

void FluType::decode(int id, jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer, id);
    }
}

void FluType::decode(int opcode, jvm::Ref<Buffer> buffer, int id) {
    if (opcode == 1) {
        color = buffer->g3();
        rgbToHsl(color);
    } else if (opcode == 2) {
        texture = buffer->g2();
        if (texture == 65535) {
            texture = -1;
        }
    } else if (opcode == 3) {
        textureScale = buffer->g2();
    } else if (opcode == 4) {
        blockShadow = false;
    }
}

} // namespace rt4
