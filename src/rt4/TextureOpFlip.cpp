// rt4/TextureOpFlip.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpFlip.h"

#include "rt4/ArrayUtils.h"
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

// ---- TextureOpFlip ---------------------------------------------------------

// client!ej.<init> ()V
TextureOpFlip::TextureOpFlip() : TextureOp(1, false) {
}

TextureOpFlip::~TextureOpFlip() {
}

// client!ej.a (ILclient!wa;Z)V
void TextureOpFlip::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->flipHorizontal = buf->g1() == 1;
    } else if (opcode == 1) {
        this->flipVertical = buf->g1() == 1;
    } else if (opcode == 2) {
        this->monochrome = buf->g1() == 1;
    }
}

// client!ej.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpFlip::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > srcColor = this->getChildColorOutput(this->flipVertical ? Texture::heightMask - row : row, 0);
        jvm::JArray<jint> srcR = srcColor[0];
        jvm::JArray<jint> srcB = srcColor[2];
        jvm::JArray<jint> srcG = srcColor[1];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        jvm::JArray<jint> destR = output[0];
        jint col = 0;
        if (this->flipHorizontal) {
            for (col = 0; col < Texture::width; col++) {
                destR[col] = srcR[Texture::widthMask - col];
                destG[col] = srcG[Texture::widthMask - col];
                destB[col] = srcB[Texture::widthMask - col];
            }
        } else {
            for (col = 0; col < Texture::width; col++) {
                destR[col] = srcR[col];
                destG[col] = srcG[col];
                destB[col] = srcB[col];
            }
        }
    }
    return output;
}

// client!ej.a (IB)[I
jvm::JArray<jint> TextureOpFlip::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> srcRow = this->getChildMonochromeOutput(0, this->flipVertical ? Texture::heightMask - row : row);
        if (this->flipHorizontal) {
            for (jint col = 0; col < Texture::width; col++) {
                output[col] = srcRow[Texture::widthMask - col];
            }
        } else {
            ArrayUtils::copy(srcRow, 0, output, 0, Texture::width);
        }
    }
    return output;
}


} // namespace rt4
