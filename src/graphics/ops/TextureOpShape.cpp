#include "graphics/ops/TextureOpShape.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpShape::TextureOpShape(int fillColor, int outlineColor, int lineWidth) {
    this->outlineColor = outlineColor;
    this->lineWidth = lineWidth;
    this->fillColor = fillColor;
}

TextureOpShape::~TextureOpShape() {
}

} // namespace rt4
