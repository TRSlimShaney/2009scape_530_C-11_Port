// rt4/TextureOpClamp.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpClamp.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpClamp --------------------------------------------------------

// client!aj.<init> ()V
TextureOpClamp::TextureOpClamp() : TextureOp(1, false) {
}

TextureOpClamp::~TextureOpClamp() {
}

// client!aj.a (ILclient!wa;Z)V
void TextureOpClamp::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->lowerBound = buf->g2();
    } else if (opcode == 1) {
        this->upperBound = buf->g2();
    } else if (opcode == 2) {
        this->monochrome = buf->g1() == 1;
    }
}

// client!aj.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpClamp::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > input = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> srcG = input[1];
        jvm::JArray<jint> srcB = input[2];
        jvm::JArray<jint> srcR = input[0];
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            jint g = srcG[i];
            jint r = srcR[i];
            jint b = srcB[i];
            if (this->lowerBound > r) {
                destR[i] = this->lowerBound;
            } else if (r > this->upperBound) {
                destR[i] = this->upperBound;
            } else {
                destR[i] = r;
            }
            if (this->lowerBound > g) {
                destG[i] = this->lowerBound;
            } else if (g <= this->upperBound) {
                destG[i] = g;
            } else {
                destG[i] = this->upperBound;
            }
            if (b < this->lowerBound) {
                destB[i] = this->lowerBound;
            } else if (this->upperBound >= b) {
                destB[i] = b;
            } else {
                destB[i] = this->upperBound;
            }
        }
    }
    return output;
}

// client!aj.a (IB)[I
jvm::JArray<jint> TextureOpClamp::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> input = this->getChildMonochromeOutput(0, row);
        for (jint i = 0; i < Texture::width; i++) {
            jint value = input[i];
            if (this->lowerBound > value) {
                output[i] = this->lowerBound;
            } else if (this->upperBound >= value) {
                output[i] = value;
            } else {
                output[i] = this->upperBound;
            }
        }
    }
    return output;
}


} // namespace rt4
