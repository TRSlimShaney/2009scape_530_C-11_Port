// rt4/TextureOpRange.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpRange.h"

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

// ---- TextureOpRange --------------------------------------------------------

// client!fh.<init> ()V
TextureOpRange::TextureOpRange() : TextureOp(1, false) {
}

TextureOpRange::~TextureOpRange() {
}

// client!fh.a (ILclient!wa;Z)V
void TextureOpRange::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->rangeMin = buffer->g2();
    } else if (opcode == 1) {
        this->rangeMax = buffer->g2();
    } else if (opcode == 2) {
        this->monochrome = buffer->g1() == 1;
    }
}

// client!fh.a (IB)[I
jvm::JArray<jint> TextureOpRange::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> childOutput = this->getChildMonochromeOutput(0, row);
        for (jint i = 0; i < Texture::width; i++) {
            output[i] = this->rangeMin + ((childOutput[i] * this->rangeSpan) >> 12);
        }
    }
    return output;
}

// client!fh.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpRange::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > childOutput = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> srcGreen = childOutput[1];
        jvm::JArray<jint> srcBlue = childOutput[2];
        jvm::JArray<jint> srcRed = childOutput[0];
        jvm::JArray<jint> dstRed = output[0];
        jvm::JArray<jint> dstGreen = output[1];
        jvm::JArray<jint> dstBlue = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            dstRed[i] = this->rangeMin + ((this->rangeSpan * srcRed[i]) >> 12);
            dstGreen[i] = ((this->rangeSpan * srcGreen[i]) >> 12) + this->rangeMin;
            dstBlue[i] = this->rangeMin + ((this->rangeSpan * srcBlue[i]) >> 12);
        }
    }
    return output;
}

// client!fh.e (I)V
void TextureOpRange::postDecode() {
    this->rangeSpan = this->rangeMax - this->rangeMin;
}


} // namespace rt4
