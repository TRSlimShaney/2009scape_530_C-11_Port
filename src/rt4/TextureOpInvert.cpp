// rt4/TextureOpInvert.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpInvert.h"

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

// ---- TextureOpInvert -------------------------------------------------------

// client!tb.<init> ()V
TextureOpInvert::TextureOpInvert() : TextureOp(1, false) {
}

TextureOpInvert::~TextureOpInvert() {
}

// client!tb.a (IB)[I
jvm::JArray<jint> TextureOpInvert::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> childOutput = this->getChildMonochromeOutput(0, row);
        for (jint i = 0; i < Texture::width; i++) {
            output[i] = 4096 - childOutput[i];
        }
    }
    return output;
}

// client!tb.a (ILclient!wa;Z)V
void TextureOpInvert::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->monochrome = buffer->g1() == 1;
    }
}

// client!tb.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpInvert::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > childOutput = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> srcBlue = childOutput[2];
        jvm::JArray<jint> srcRed = childOutput[0];
        jvm::JArray<jint> srcGreen = childOutput[1];
        jvm::JArray<jint> dstRed = output[0];
        jvm::JArray<jint> dstGreen = output[1];
        jvm::JArray<jint> dstBlue = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            dstRed[i] = 4096 - srcRed[i];
            dstGreen[i] = 4096 - srcGreen[i];
            dstBlue[i] = 4096 - srcBlue[i];
        }
    }
    return output;
}


} // namespace rt4
