// rt4/TextureOpStripes.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpStripes.h"

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpStripes ------------------------------------------------------

// client!d.<init> ()V
TextureOpStripes::TextureOpStripes() : TextureOp(0, true) {
}

TextureOpStripes::~TextureOpStripes() {
}

// client!d.e (I)V
void TextureOpStripes::postDecode() {
    this->initStripes();
}

// client!d.h (I)V
void TextureOpStripes::initStripes() {
    jint offset = 0;
    this->stripeEnds = jvm::JArray<jint>(this->stripeCount + 1);
    jint stripeStep = jvm::idiv(4096, this->stripeCount);
    this->stripeStarts = jvm::JArray<jint>(this->stripeCount + 1);
    jint stripeSpan = (this->stripeWidth * stripeStep) >> 12;
    for (jint i = 0; i < this->stripeCount; i++) {
        this->stripeStarts[i] = offset;
        this->stripeEnds[i] = offset + stripeSpan;
        offset += stripeStep;
    }
    this->stripeStarts[this->stripeCount] = 4096;
    this->stripeEnds[this->stripeCount] = this->stripeEnds[0] + 4096;
}

// client!d.a (ILclient!wa;Z)V
void TextureOpStripes::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->stripeCount = buf->g1();
    } else if (opcode == 1) {
        this->stripeWidth = buf->g2();
    } else if (opcode == 2) {
        this->direction = buf->g1();
    }
}

// client!d.a (IB)[I
jvm::JArray<jint> TextureOpStripes::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint y = Texture::heightFractions[row];
        jint i = 0;
        if (this->direction == 0) {
            jshort value = (jshort)0;
            for (i = 0; i < this->stripeCount; i++) {
                if (this->stripeStarts[i] <= y && y < this->stripeStarts[i + 1]) {
                    if (y < this->stripeEnds[i]) {
                        value = (jshort)4096;
                    }
                    break;
                }
            }
            ArrayUtils::fill(output, 0, Texture::width, (jint)value);
        } else {
            for (jint col = 0; col < Texture::width; col++) {
                jint x = Texture::widthFractions[col];
                i = 0;
                jint coord = this->direction;
                if (coord == 1) {
                    i = x;
                } else if (coord == 2) {
                    i = ((x + y - 4096) >> 1) + 2048;
                } else if (coord == 3) {
                    i = ((x - y) >> 1) + 2048;
                }
                jshort value = (jshort)0;
                for (coord = 0; coord < this->stripeCount; coord++) {
                    if (this->stripeStarts[coord] <= i && i < this->stripeStarts[coord + 1]) {
                        if (i < this->stripeEnds[coord]) {
                            value = (jshort)4096;
                        }
                        break;
                    }
                }
                output[col] = (jint)value;
            }
        }
    }
    return output;
}


} // namespace rt4
