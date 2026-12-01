// rt4/TextureOpBumpMap.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpBumpMap.h"

#include <cmath>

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

// ---- TextureOpBumpMap ------------------------------------------------------

// client!pk.<init> ()V
TextureOpBumpMap::TextureOpBumpMap() : TextureOp(1, true) {
    this->lightDirection = jvm::JArray<jint>(3);  // field initializer
}

TextureOpBumpMap::~TextureOpBumpMap() {
}

// client!pk.a (ILclient!wa;Z)V
void TextureOpBumpMap::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->bumpStrength = buf->g2();
    } else if (opcode == 1) {
        this->lightAzimuth = buf->g2();
    } else if (opcode == 2) {
        this->lightElevation = buf->g2();
    }
}

// client!pk.e (I)V
void TextureOpBumpMap::postDecode() {
    this->computeDirectionVector();
}

// client!pk.a (IB)[I
jvm::JArray<jint> TextureOpBumpMap::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint bumpScale = (Texture::widthScale * this->bumpStrength) >> 12;
        jvm::JArray<jint> prevRow = this->getChildMonochromeOutput(0, Texture::heightMask & (row - 1));
        jvm::JArray<jint> curRow = this->getChildMonochromeOutput(0, row);
        jvm::JArray<jint> nextRow = this->getChildMonochromeOutput(0, (row + 1) & Texture::heightMask);
        for (jint i = 0; i < Texture::width; i++) {
            jint dx = ((curRow[Texture::widthMask & (i - 1)] - curRow[(i + 1) & Texture::widthMask]) * bumpScale) >> 12;
            jint dy = (bumpScale * (nextRow[i] - prevRow[i])) >> 12;
            jint absDx = dx >> 4;
            if (absDx < 0) {
                absDx = -absDx;
            }
            if (absDx > 255) {
                absDx = 255;
            }
            jint absDy = dy >> 4;
            if (absDy < 0) {
                absDy = -absDy;
            }
            if (absDy > 255) {
                absDy = 255;
            }
            jint normalZ = MonochromeImageCache::normalBrightnessLookup[((absDy * (absDy + 1)) >> 1) + absDx] & 0xFF;
            jint normalY = (dy * normalZ) >> 8;
            jint normalX = (normalZ * dx) >> 8;
            jint dotY = (normalY * this->lightDirection[1]) >> 12;
            jint dotX = (this->lightDirection[0] * normalX) >> 12;
            jint scaledZ = (normalZ * 4096) >> 8;
            jint dotZ = (scaledZ * this->lightDirection[2]) >> 12;
            output[i] = dotZ + dotY + dotX;
        }
    }
    return output;
}

// client!pk.g (B)V
void TextureOpBumpMap::computeDirectionVector() {
    jdouble cosElev = std::cos((jdouble)((jfloat)this->lightElevation / 4096.0f));
    this->lightDirection[0] = jvm::d2i((cosElev * 4096.0 * std::sin((jdouble)((jfloat)this->lightAzimuth / 4096.0f))));
    this->lightDirection[1] = jvm::d2i((std::cos((jdouble)((jfloat)this->lightAzimuth / 4096.0f)) * cosElev * 4096.0));
    this->lightDirection[2] = jvm::d2i((std::sin((jdouble)((jfloat)this->lightElevation / 4096.0f)) * 4096.0));
    jint zSq = (this->lightDirection[2] * this->lightDirection[2]) >> 12;
    jint ySq = (this->lightDirection[1] * this->lightDirection[1]) >> 12;
    jint xSq = (this->lightDirection[0] * this->lightDirection[0]) >> 12;
    jint magnitude = jvm::d2i((std::sqrt((jdouble)((xSq + ySq + zSq) >> 12)) * 4096.0));
    if (magnitude != 0) {
        this->lightDirection[2] = jvm::idiv((this->lightDirection[2] << 12), magnitude);
        this->lightDirection[0] = jvm::idiv((this->lightDirection[0] << 12), magnitude);
        this->lightDirection[1] = jvm::idiv((this->lightDirection[1] << 12), magnitude);
    }
}


} // namespace rt4
