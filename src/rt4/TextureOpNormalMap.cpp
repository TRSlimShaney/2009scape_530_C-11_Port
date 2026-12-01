// rt4/TextureOpNormalMap.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpNormalMap.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpNormalMap ----------------------------------------------------

// client!an.<init> ()V
TextureOpNormalMap::TextureOpNormalMap() : TextureOp(1, false) {
}

TextureOpNormalMap::~TextureOpNormalMap() {
}

// client!an.a (ILclient!wa;Z)V
void TextureOpNormalMap::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->strength = buf->g2();
    } else if (opcode == 1) {
        this->biased = buf->g1() == 1;
    }
}

// client!an.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpNormalMap::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jint> prevRow = this->getChildMonochromeOutput(0, Texture::heightMask & (row - 1));
        jvm::JArray<jint> curRow = this->getChildMonochromeOutput(0, row);
        jvm::JArray<jint> nextRow = this->getChildMonochromeOutput(0, (row + 1) & Texture::heightMask);
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        for (jint col = 0; col < Texture::width; col++) {
            jint dy = this->strength * (nextRow[col] - prevRow[col]);
            jint dx = this->strength * (curRow[(col + 1) & Texture::widthMask] - curRow[Texture::widthMask & (col - 1)]);
            jint dyNorm = dy >> 12;
            jint dxNorm = dx >> 12;
            jint dySq = (dyNorm * dyNorm) >> 12;
            jint dxSq = (dxNorm * dxNorm) >> 12;
            jint length = jvm::d2i((std::sqrt((jdouble)((jfloat)(dxSq + dySq + 4096) / 4096.0f)) * 4096.0));
            jint normalX = 0;
            jint normalY = 0;
            jint normalZ = 0;
            if (length == 0) {
                normalZ = 0;
                normalX = 0;
                normalY = 0;
            } else {
                normalZ = jvm::idiv(16777216, length);
                normalY = jvm::idiv(dy, length);
                normalX = jvm::idiv(dx, length);
            }
            if (this->biased) {
                normalY = (normalY >> 1) + 2048;
                normalZ = (normalZ >> 1) + 2048;
                normalX = (normalX >> 1) + 2048;
            }
            destR[col] = normalX;
            destG[col] = normalY;
            destB[col] = normalZ;
        }
    }
    return output;
}


} // namespace rt4
