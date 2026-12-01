// rt4/TextureOpColorReplace.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpColorReplace.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpColorReplace -------------------------------------------------

// client!sk.<init> ()V
TextureOpColorReplace::TextureOpColorReplace() : TextureOp(1, false) {
    this->targetColor = jvm::JArray<jint>(3);  // field initializer
}

TextureOpColorReplace::~TextureOpColorReplace() {
}

// client!sk.a (ILclient!wa;Z)V
void TextureOpColorReplace::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->tolerance = buf->g2();
    } else if (opcode == 1) {
        this->blueMultiplier = buf->g2();
    } else if (opcode == 2) {
        this->greenMultiplier = buf->g2();
    } else if (opcode == 3) {
        this->redMultiplier = buf->g2();
    } else if (opcode == 4) {
        jint packed = buf->g3();
        this->targetColor[2] = (packed >> 12) & 0x0;
        this->targetColor[1] = (packed >> 4) & 0xFF0;
        this->targetColor[0] = (packed & 0xFF0000) << 4;
    }
}

// client!sk.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpColorReplace::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > input = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> srcR = input[0];
        jvm::JArray<jint> srcG = input[1];
        jvm::JArray<jint> srcB = input[2];
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            jint r = srcR[i];
            jint diff = r - this->targetColor[0];
            if (diff < 0) {
                diff = -diff;
            }
            if (this->tolerance < diff) {
                destR[i] = r;
                destG[i] = srcG[i];
                destB[i] = srcB[i];
            } else {
                jint g = srcG[i];
                diff = g - this->targetColor[1];
                if (diff < 0) {
                    diff = -diff;
                }
                if (diff > this->tolerance) {
                    destR[i] = r;
                    destG[i] = g;
                    destB[i] = srcB[i];
                } else {
                    jint b = srcB[i];
                    diff = b - this->targetColor[2];
                    if (diff < 0) {
                        diff = -diff;
                    }
                    if (diff <= this->tolerance) {
                        destR[i] = (this->redMultiplier * r) >> 12;
                        destG[i] = (this->greenMultiplier * g) >> 12;
                        destB[i] = (this->blueMultiplier * b) >> 12;
                    } else {
                        destR[i] = r;
                        destG[i] = g;
                        destB[i] = b;
                    }
                }
            }
        }
    }
    return output;
}


} // namespace rt4
