// rt4/TextureOpDiamond.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpDiamond.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpDiamond ------------------------------------------------------

// client!sa.<init> ()V
TextureOpDiamond::TextureOpDiamond() : TextureOp(0, true) {
}

TextureOpDiamond::~TextureOpDiamond() {
}

// client!sa.a (IB)[I
jvm::JArray<jint> TextureOpDiamond::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint y = Texture::heightFractions[row];
        for (jint col = 0; col < Texture::width; col++) {
            jint x = Texture::widthFractions[col];
            jint dist = 0;
            if (x > this->borderWidth && 4096 - this->borderWidth > x && 2048 - this->borderWidth < y && y < this->borderWidth + 2048) {
                dist = 2048 - x;
                dist = dist < 0 ? -dist : dist;
                dist <<= 12;
                dist = jvm::idiv(dist, 2048 - this->borderWidth);
                output[col] = 4096 - dist;
            } else if (x > 2048 - this->borderWidth && x < this->borderWidth + 2048) {
                dist = y - 2048;
                dist = dist >= 0 ? dist : -dist;
                dist -= this->borderWidth;
                dist <<= 12;
                output[col] = jvm::idiv(dist, (2048 - this->borderWidth));
            } else if ((y < this->borderWidth) || (4096 - this->borderWidth < y)) {
                dist = x - 2048;
                jint absDist = dist < 0 ? -dist : dist;
                jint borderDist = absDist - this->borderWidth;
                jint scaled = borderDist << 12;
                output[col] = jvm::idiv(scaled, (2048 - this->borderWidth));
            } else if (this->borderWidth <= x && x <= 4096 - this->borderWidth) {
                output[col] = 0;
            } else {
                dist = 2048 - y;
                dist = dist < 0 ? -dist : dist;
                dist <<= 12;
                dist = jvm::idiv(dist, 2048 - this->borderWidth);
                output[col] = 4096 - dist;
            }
        }
    }
    return output;
}

// client!sa.a (ILclient!wa;Z)V
void TextureOpDiamond::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->borderWidth = buf->g2();
    }
}


} // namespace rt4
