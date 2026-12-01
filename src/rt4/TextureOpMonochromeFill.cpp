// rt4/TextureOpMonochromeFill.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpMonochromeFill.h"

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

// ---- TextureOpMonochromeFill -----------------------------------------------

// client!mi.<init> (I)V
TextureOpMonochromeFill::TextureOpMonochromeFill(jint value) : TextureOp(0, true) {
    this->fillValue = 4096;
    this->fillValue = value;
}

// client!mi.<init> ()V
TextureOpMonochromeFill::TextureOpMonochromeFill() : TextureOpMonochromeFill(4096) {
}

TextureOpMonochromeFill::~TextureOpMonochromeFill() {
}

// client!mi.a (ILclient!wa;Z)V
void TextureOpMonochromeFill::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->fillValue = (buffer->g1() << 12) / 255;
    }
}

// client!mi.a (IB)[I
jvm::JArray<jint> TextureOpMonochromeFill::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        ArrayUtils::fill(output, 0, Texture::width, this->fillValue);
    }
    return output;
}


} // namespace rt4
