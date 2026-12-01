// rt4/TextureOpHorizontalGradient.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpHorizontalGradient.h"

#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpHorizontalGradient -------------------------------------------

// client!rl.<init> ()V
TextureOpHorizontalGradient::TextureOpHorizontalGradient() : TextureOp(0, true) {
}

TextureOpHorizontalGradient::~TextureOpHorizontalGradient() {
}

// client!rl.a (IB)[I
jvm::JArray<jint> TextureOpHorizontalGradient::getMonochromeOutput(jint y) {
    return Texture::widthFractions;
}


} // namespace rt4
