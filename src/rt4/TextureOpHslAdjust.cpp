#include "rt4/TextureOpHslAdjust.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpHslAdjust::TextureOpHslAdjust() : TextureOp(1, false) {
}

TextureOpHslAdjust::~TextureOpHslAdjust() {
}

void TextureOpHslAdjust::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        hueShift = buf->g2b();
    } else if (opcode == 1) {
        saturationShift = (buf->g1b() << 12) / 100;
    } else if (opcode == 2) {
        lightnessShift = (buf->g1b() << 12) / 100;
    }
}

void TextureOpHslAdjust::hslToRgb(int l, int s, int h) {
    int q = l <= 2048 ? (l * (s + 4096)) >> 12 : l + s - ((l * s) >> 12);
    if (q <= 0) {
        red = green = blue = l;
        return;
    }
    int hue6 = h * 6;
    int p = l + l - q;
    int sector = hue6 >> 12;
    int chroma = jvm::idiv(((q - p) << 12), q);
    int frac = hue6 - (sector << 12);
    int chromaScaled = (q * chroma) >> 12;
    int ramp = (chromaScaled * frac) >> 12;
    int ascending = ramp + p;
    int descending = q - ramp;
    if (sector == 0) {
        blue = p;
        red = q;
        green = ascending;
    } else if (sector == 1) {
        blue = p;
        green = q;
        red = descending;
    } else if (sector == 2) {
        red = p;
        green = q;
        blue = ascending;
    } else if (sector == 3) {
        green = descending;
        blue = q;
        red = p;
    } else if (sector == 4) {
        blue = q;
        red = ascending;
        green = p;
    } else if (sector == 5) {
        green = p;
        red = q;
        blue = descending;
    }
}

void TextureOpHslAdjust::rgbToHsl(int r, int g, int b) {
    int rgMax = r > g ? r : g;
    int max_ = b <= rgMax ? rgMax : b;
    int rgMin = g > r ? r : g;
    int min_ = b >= rgMin ? rgMin : b;
    int delta = max_ - min_;
    if (delta > 0) {
        int dg = jvm::idiv(((max_ - g) << 12), delta);
        int dr = jvm::idiv(((max_ - r) << 12), delta);
        int db = jvm::idiv(((max_ - b) << 12), delta);
        if (r == max_) {
            hue = min_ == g ? db + 20480 : -dg + 4096;
        } else if (max_ == g) {
            hue = min_ == b ? dr + 4096 : -db + 12288;
        } else {
            hue = min_ == r ? dg + 12288 : -dr + 20480;
        }
        hue /= 6;
    } else {
        hue = 0;
    }
    lightness = (min_ + max_) / 2;
    if (lightness > 0 && lightness < 4096) {
        saturation = jvm::idiv((delta << 12), (lightness > 2048 ? 8192 - lightness * 2 : lightness * 2));
    } else {
        saturation = 0;
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpHslAdjust::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > input = getChildColorOutput(row, 0);
        jvm::JArray<int> srcR = input[0];
        jvm::JArray<int> srcG = input[1];
        jvm::JArray<int> srcB = input[2];
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> destB = output[2];
        jvm::JArray<int> destR = output[0];
        for (int i = 0; i < Texture::width; i++) {
            rgbToHsl(srcR[i], srcG[i], srcB[i]);
            lightness += lightnessShift;
            if (lightness < 0) {
                lightness = 0;
            }
            saturation += saturationShift;
            if (lightness > 4096) {
                lightness = 4096;
            }
            if (saturation < 0) {
                saturation = 0;
            }
            if (saturation > 4096) {
                saturation = 4096;
            }
            for (hue += hueShift; hue < 0; hue += 4096) {
            }
            while (hue > 4096) {
                hue -= 4096;
            }
            hslToRgb(lightness, saturation, hue);
            destR[i] = red;
            destG[i] = green;
            destB[i] = blue;
        }
    }
    return output;
}

} // namespace rt4
