// rt4/TextureOpPolarDistort.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpPolarDistort.h"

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

// ---- TextureOpPolarDistort -------------------------------------------------

// client!ke.<init> ()V
TextureOpPolarDistort::TextureOpPolarDistort() : TextureOp(3, false) {
}

TextureOpPolarDistort::~TextureOpPolarDistort() {
}

// client!ke.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpPolarDistort::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jint> angleInput = this->getChildMonochromeOutput(1, row);
        jvm::JArray<jint> radiusInput = this->getChildMonochromeOutput(2, row);
        jvm::JArray<jint> destB = output[2];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destR = output[0];
        for (jint col = 0; col < Texture::width; col++) {
            jint angle = ((angleInput[col] * 255) >> 12) & 0xFF;
            jint radius = (radiusInput[col] * this->amplitude) >> 12;
            jint dx = (radius * TextureOp::COSINE[angle]) >> 12;
            jint dy = (TextureOp::SINE[angle] * radius) >> 12;
            jint srcX = ((dx >> 12) + col) & Texture::widthMask;
            jint srcY = Texture::heightMask & (row + (dy >> 12));
            jvm::JArray<jvm::JArray<jint> > srcColor = this->getChildColorOutput(srcY, 0);
            destR[col] = srcColor[0][srcX];
            destG[col] = srcColor[1][srcX];
            destB[col] = srcColor[2][srcX];
        }
    }
    return output;
}

// client!ke.a (IB)[I
jvm::JArray<jint> TextureOpPolarDistort::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> angleInput = this->getChildMonochromeOutput(1, row);
        jvm::JArray<jint> radiusInput = this->getChildMonochromeOutput(2, row);
        for (jint col = 0; col < Texture::width; col++) {
            jint radius = (this->amplitude * radiusInput[col]) >> 12;
            jint angle = (angleInput[col] >> 4) & 0xFF;
            jint dx = (TextureOp::COSINE[angle] * radius) >> 12;
            jint dy = (TextureOp::SINE[angle] * radius) >> 12;
            jint srcX = Texture::widthMask & ((dx >> 12) + col);
            jint srcY = Texture::heightMask & ((dy >> 12) + row);
            jvm::JArray<jint> srcRow = this->getChildMonochromeOutput(0, srcY);
            output[col] = srcRow[srcX];
        }
    }
    return output;
}

// client!ke.a (ILclient!wa;Z)V
void TextureOpPolarDistort::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->amplitude = buf->g2() << 4;
    } else if (opcode == 1) {
        this->monochrome = buf->g1() == 1;
    }
}

// client!ke.e (I)V
void TextureOpPolarDistort::postDecode() {
    TextureOp::createTrigonometryTables();
}


} // namespace rt4
