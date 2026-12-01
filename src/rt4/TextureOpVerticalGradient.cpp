// rt4/TextureOpVerticalGradient.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpVerticalGradient.h"

#include "rt4/ArrayUtils.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpVerticalGradient ---------------------------------------------

// client!qg.<init> ()V
TextureOpVerticalGradient::TextureOpVerticalGradient() : TextureOp(0, true) {
}

TextureOpVerticalGradient::~TextureOpVerticalGradient() {
}

// client!qg.a (IB)[I
jvm::JArray<jint> TextureOpVerticalGradient::getMonochromeOutput(jint y) {
    jvm::JArray<jint> dest = this->monochromeImageCache->get(y);
    if (this->monochromeImageCache->invalid) {
        ArrayUtils::fill(dest, 0, Texture::width, Texture::heightFractions[y]);
    }
    return dest;
}


} // namespace rt4
