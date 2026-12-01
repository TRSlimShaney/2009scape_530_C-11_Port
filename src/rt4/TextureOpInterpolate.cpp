// rt4/TextureOpInterpolate.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpInterpolate.h"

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

// ---- TextureOpInterpolate --------------------------------------------------

// client!bl.<init> ()V
TextureOpInterpolate::TextureOpInterpolate() : TextureOp(3, false) {
}

TextureOpInterpolate::~TextureOpInterpolate() {
}

// client!bl.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpInterpolate::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jint> mask = this->getChildMonochromeOutput(2, row);
        jvm::JArray<jvm::JArray<jint> > inputA = this->getChildColorOutput(row, 0);
        jvm::JArray<jvm::JArray<jint> > inputB = this->getChildColorOutput(row, 1);
        jvm::JArray<jint> destB = output[2];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> srcAR = inputA[0];
        jvm::JArray<jint> srcAG = inputA[1];
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> srcBR = inputB[0];
        jvm::JArray<jint> srcAB = inputA[2];
        jvm::JArray<jint> srcBB = inputB[2];
        jvm::JArray<jint> srcBG = inputB[1];
        for (jint col = 0; col < Texture::width; col++) {
            jint blend = mask[col];
            if (blend == 4096) {
                destR[col] = srcAR[col];
                destG[col] = srcAG[col];
                destB[col] = srcAB[col];
            } else if (blend == 0) {
                destR[col] = srcBR[col];
                destG[col] = srcBG[col];
                destB[col] = srcBB[col];
            } else {
                jint invBlend = 4096 - blend;
                destR[col] = (invBlend * srcBR[col] + blend * srcAR[col]) >> 12;
                destG[col] = (invBlend * srcBG[col] + srcAG[col] * blend) >> 12;
                destB[col] = (srcBB[col] * invBlend + srcAB[col] * blend) >> 12;
            }
        }
    }
    return output;
}

// client!bl.a (ILclient!wa;Z)V
void TextureOpInterpolate::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->monochrome = buf->g1() == 1;
    }
}

// client!bl.a (IB)[I
jvm::JArray<jint> TextureOpInterpolate::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> inputA = this->getChildMonochromeOutput(0, row);
        jvm::JArray<jint> inputB = this->getChildMonochromeOutput(1, row);
        jvm::JArray<jint> mask = this->getChildMonochromeOutput(2, row);
        for (jint col = 0; col < Texture::width; col++) {
            jint blend = mask[col];
            if (blend == 4096) {
                output[col] = inputA[col];
            } else if (blend == 0) {
                output[col] = inputB[col];
            } else {
                output[col] = (blend * inputA[col] + (4096 - blend) * inputB[col]) >> 12;
            }
        }
    }
    return output;
}


} // namespace rt4
