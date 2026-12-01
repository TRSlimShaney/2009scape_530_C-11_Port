// rt4/TextureOpHslAdjust.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpHslAdjust ----------------------------------------------------

// client!hk.<init> ()V
TextureOpHslAdjust::TextureOpHslAdjust() : TextureOp(1, false) {
}

TextureOpHslAdjust::~TextureOpHslAdjust() {
}

// client!hk.a (ILclient!wa;Z)V
void TextureOpHslAdjust::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->hueShift = buf->g2b();
    } else if (opcode == 1) {
        this->saturationShift = (buf->g1b() << 12) / 100;
    } else if (opcode == 2) {
        this->lightnessShift = (buf->g1b() << 12) / 100;
    }
}

// client!hk.a (IIII)V
void TextureOpHslAdjust::hslToRgb(jint l, jint s, jint h) {
    jint q = l <= 2048 ? (l * (s + 4096)) >> 12 : l + s - ((l * s) >> 12);
    if (q <= 0) {
        this->red = this->green = this->blue = l;
        return;
    }
    jint hue6 = h * 6;
    jint p = l + l - q;
    jint sector = hue6 >> 12;
    jint chroma = jvm::idiv(((q - p) << 12), q);
    jint frac = hue6 - (sector << 12);
    jint chromaScaled = (q * chroma) >> 12;
    jint ramp = (chromaScaled * frac) >> 12;
    jint ascending = ramp + p;
    jint descending = q - ramp;
    if (sector == 0) {
        this->blue = p;
        this->red = q;
        this->green = ascending;
    } else if (sector == 1) {
        this->blue = p;
        this->green = q;
        this->red = descending;
    } else if (sector == 2) {
        this->red = p;
        this->green = q;
        this->blue = ascending;
    } else if (sector == 3) {
        this->green = descending;
        this->blue = q;
        this->red = p;
    } else if (sector == 4) {
        this->blue = q;
        this->red = ascending;
        this->green = p;
    } else if (sector == 5) {
        this->green = p;
        this->red = q;
        this->blue = descending;
    }
}

// client!hk.a (BIII)V
void TextureOpHslAdjust::rgbToHsl(jint r, jint g, jint b) {
    jint rgMax = r > g ? r : g;
    jint max_ = b <= rgMax ? rgMax : b;
    jint rgMin = g > r ? r : g;
    jint min_ = b >= rgMin ? rgMin : b;
    jint delta = max_ - min_;
    if (delta > 0) {
        jint dg = jvm::idiv(((max_ - g) << 12), delta);
        jint dr = jvm::idiv(((max_ - r) << 12), delta);
        jint db = jvm::idiv(((max_ - b) << 12), delta);
        if (r == max_) {
            this->hue = min_ == g ? db + 20480 : -dg + 4096;
        } else if (max_ == g) {
            this->hue = min_ == b ? dr + 4096 : -db + 12288;
        } else {
            this->hue = min_ == r ? dg + 12288 : -dr + 20480;
        }
        this->hue /= 6;
    } else {
        this->hue = 0;
    }
    this->lightness = (min_ + max_) / 2;
    if (this->lightness > 0 && this->lightness < 4096) {
        this->saturation = jvm::idiv((delta << 12), (this->lightness > 2048 ? 8192 - this->lightness * 2 : this->lightness * 2));
    } else {
        this->saturation = 0;
    }
}

// client!hk.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpHslAdjust::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > input = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> srcR = input[0];
        jvm::JArray<jint> srcG = input[1];
        jvm::JArray<jint> srcB = input[2];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        jvm::JArray<jint> destR = output[0];
        for (jint i = 0; i < Texture::width; i++) {
            this->rgbToHsl(srcR[i], srcG[i], srcB[i]);
            this->lightness += this->lightnessShift;
            if (this->lightness < 0) {
                this->lightness = 0;
            }
            this->saturation += this->saturationShift;
            if (this->lightness > 4096) {
                this->lightness = 4096;
            }
            if (this->saturation < 0) {
                this->saturation = 0;
            }
            if (this->saturation > 4096) {
                this->saturation = 4096;
            }
            for (this->hue += this->hueShift; this->hue < 0; this->hue += 4096) {
            }
            while (this->hue > 4096) {
                this->hue -= 4096;
            }
            this->hslToRgb(this->lightness, this->saturation, this->hue);
            destR[i] = this->red;
            destG[i] = this->green;
            destB[i] = this->blue;
        }
    }
    return output;
}


} // namespace rt4
