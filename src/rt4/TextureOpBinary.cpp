// rt4/TextureOpBinary.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpBinary.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpBinary -------------------------------------------------------

// client!ca.<init> ()V
TextureOpBinary::TextureOpBinary() : TextureOp(1, true) {
}

TextureOpBinary::~TextureOpBinary() {
}

// client!ca.a (IB)[I
jvm::JArray<jint> TextureOpBinary::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jint> childOutput = this->getChildMonochromeOutput(0, row);
        for (jint i = 0; i < Texture::width; i++) {
            jint value = childOutput[i];
            output[i] = this->minValue <= value && value <= this->maxValue ? 4096 : 0;
        }
    }
    return output;
}

// client!ca.a (ILclient!wa;Z)V
void TextureOpBinary::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->minValue = buffer->g2();
    } else if (opcode == 1) {
        this->maxValue = buffer->g2();
    }
}


} // namespace rt4
