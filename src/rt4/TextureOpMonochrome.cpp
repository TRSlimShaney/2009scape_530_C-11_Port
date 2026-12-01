// rt4/TextureOpMonochrome.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpMonochrome.h"

#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpMonochrome ---------------------------------------------------

// client!fn.<init> ()V
TextureOpMonochrome::TextureOpMonochrome() : TextureOp(1, true) {
}

TextureOpMonochrome::~TextureOpMonochrome() {
}

// client!fn.a (IB)[I
jvm::JArray<jint> TextureOpMonochrome::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jvm::JArray<jvm::JArray<jint> > childOutput = this->getChildColorOutput(row, 0);
        jvm::JArray<jint> redChannel = childOutput[0];
        jvm::JArray<jint> blueChannel = childOutput[2];
        jvm::JArray<jint> greenChannel = childOutput[1];
        for (jint i = 0; i < Texture::width; i++) {
            output[i] = (blueChannel[i] + redChannel[i] + greenChannel[i]) / 3;
        }
    }
    return output;
}


} // namespace rt4
