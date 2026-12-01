// rt4/TextureOpColorFill.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpColorFill.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpColorFill ----------------------------------------------------

// client!fm.<init> (I)V
TextureOpColorFill::TextureOpColorFill(jint color) : TextureOp(0, false) {
    this->setColor(color);
}

// client!fm.<init> ()V
TextureOpColorFill::TextureOpColorFill() : TextureOpColorFill(0) {
}

TextureOpColorFill::~TextureOpColorFill() {
}

// client!fm.a (BI)V
void TextureOpColorFill::setColor(jint color) {
    this->green = (color >> 4) & 0xFF0;
    this->blue = (color & 0xFF) << 4;
    this->red = (color >> 12) & 0xFF0;
}

// client!fm.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpColorFill::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jint> redChannel = output[0];
        jvm::JArray<jint> greenChannel = output[1];
        jvm::JArray<jint> blueChannel = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            redChannel[i] = this->red;
            greenChannel[i] = this->green;
            blueChannel[i] = this->blue;
        }
    }
    return output;
}

// client!fm.a (ILclient!wa;Z)V
void TextureOpColorFill::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->setColor(buffer->g3());
    }
}


} // namespace rt4
