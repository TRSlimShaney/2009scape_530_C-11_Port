#include "rt4/TextureOpShape.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpShape::TextureOpShape(int fillColor, int outlineColor, int lineWidth) {
    this->outlineColor = outlineColor;
    this->lineWidth = lineWidth;
    this->fillColor = fillColor;
}

TextureOpShape::~TextureOpShape() {
}

} // namespace rt4
