// rt4/TextureOpNoise.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpNoise.h"

#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpNoise --------------------------------------------------------

// client!rj.<init> ()V
TextureOpNoise::TextureOpNoise() : TextureOp(0, true) {
}

TextureOpNoise::~TextureOpNoise() {
}

// client!rj.c (III)I
jint TextureOpNoise::hashNoise(jint x, jint y) {
    jint hash = y + x * 57;
    jint shifted = hash ^ (hash << 1);
    return 4096 - ((shifted * (shifted * shifted * 15731 + 789221) + 1376312589) & 2147483647) / 262144;
}

// client!rj.a (IB)[I
jvm::JArray<jint> TextureOpNoise::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint rowFraction = Texture::heightFractions[row];
        for (jint i = 0; i < Texture::width; i++) {
            output[i] = this->hashNoise(rowFraction, Texture::widthFractions[i]) % 4096;
        }
    }
    return output;
}


} // namespace rt4
