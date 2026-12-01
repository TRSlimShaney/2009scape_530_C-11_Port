// rt4/TextureOpEmboss.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpEmboss.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpEmboss -------------------------------------------------------

// client!pg.<init> ()V
TextureOpEmboss::TextureOpEmboss() : TextureOp(1, true) {
}

TextureOpEmboss::~TextureOpEmboss() {
}

// client!pg.a (IB)[I
jvm::JArray<jint> TextureOpEmboss::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> prevRow = this->getChildMonochromeOutput(0, (row - 1) & Texture::heightMask);
        jvm::JArray<jint> currRow = this->getChildMonochromeOutput(0, row);
        jvm::JArray<jint> nextRow = this->getChildMonochromeOutput(0, Texture::heightMask & (row + 1));
        for (jint i = 0; i < Texture::width; i++) {
            jint dy = (nextRow[i] - prevRow[i]) * this->bumpStrength;
            jint dx = this->bumpStrength * (currRow[Texture::widthMask & (i + 1)] - currRow[(i - 1) & Texture::widthMask]);
            jint dxNorm = dx >> 12;
            jint dyNorm = dy >> 12;
            jint dxSq = (dxNorm * dxNorm) >> 12;
            jint dySq = (dyNorm * dyNorm) >> 12;
            jint magnitude = jvm::d2i((std::sqrt((jdouble)((jfloat)(dySq + dxSq + 4096) / 4096.0f)) * 4096.0));
            jint lighting = magnitude == 0 ? 0 : jvm::idiv(16777216, magnitude);
            output[i] = 4096 - lighting;
        }
    }
    return output;
}

// client!pg.a (ILclient!wa;Z)V
void TextureOpEmboss::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->bumpStrength = buffer->g2();
    }
}


} // namespace rt4
