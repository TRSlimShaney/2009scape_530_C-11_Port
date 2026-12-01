// rt4/TextureOpColorMultiply.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpColorMultiply.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpColorMultiply ------------------------------------------------

// client!mg.<init> ()V
TextureOpColorMultiply::TextureOpColorMultiply() : TextureOp(1, false) {
}

TextureOpColorMultiply::~TextureOpColorMultiply() {
}

// client!mg.a (ILclient!wa;Z)V
void TextureOpColorMultiply::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->redMultiplier = buffer->g2();
    } else if (opcode == 1) {
        this->greenMultiplier = buffer->g2();
    } else if (opcode == 2) {
        this->blueMultiplier = buffer->g2();
    }
}

// client!mg.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpColorMultiply::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > childOutput = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> srcRed = childOutput[0];
        jvm::JArray<jint> srcGreen = childOutput[1];
        jvm::JArray<jint> srcBlue = childOutput[2];
        jvm::JArray<jint> dstGreen = output[1];
        jvm::JArray<jint> dstRed = output[0];
        jvm::JArray<jint> dstBlue = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            jint red = srcRed[i];
            jint green = srcGreen[i];
            jint blue = srcBlue[i];
            if (red == blue && green == blue) {
                dstRed[i] = (this->redMultiplier * red) >> 12;
                dstGreen[i] = (blue * this->greenMultiplier) >> 12;
                dstBlue[i] = (green * this->blueMultiplier) >> 12;
            } else {
                dstRed[i] = this->redMultiplier;
                dstGreen[i] = this->greenMultiplier;
                dstBlue[i] = this->blueMultiplier;
            }
        }
    }
    return output;
}


} // namespace rt4
