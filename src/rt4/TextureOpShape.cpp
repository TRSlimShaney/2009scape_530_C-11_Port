// rt4/TextureOpShape.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpShape.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpShape --------------------------------------------------------

// client!kf.<init> (III)V
TextureOpShape::TextureOpShape(jint fillColor, jint outlineColor, jint lineWidth) {
    this->outlineColor = outlineColor;
    this->lineWidth = lineWidth;
    this->fillColor = fillColor;
}

TextureOpShape::~TextureOpShape() {
}


} // namespace rt4
