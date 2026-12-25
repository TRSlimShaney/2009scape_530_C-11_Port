#include "rt4/TextureOpShapeRect.h"

#include "rt4/Buffer.h"
#include "rt4/TextureOpShape.h"
#include "rt4/TextureOpShapeRasterizer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpShapeRect::TextureOpShapeRect(int startX, int startY, int endX, int endY, int outlineColor, int lineWidth) : TextureOpShape(-1, outlineColor, lineWidth) {
    this->endY = endY;
    this->startY = startY;
    this->startX = startX;
    this->endX = endX;
}

TextureOpShapeRect::~TextureOpShapeRect() {
}

jvm::Ref<TextureOpShapeRect> TextureOpShapeRect::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeRect> { int seq1 = buf->g2b(); int seq2 = buf->g2b(); int seq3 = buf->g2b(); int seq4 = buf->g2b(); int seq5 = buf->g3(); return jvm::jnew<TextureOpShapeRect>(seq1, seq2, seq3, seq4, seq5, buf->g1()); }();
}

void TextureOpShapeRect::renderBorderedShape(int h, int w) {
}

void TextureOpShapeRect::renderFilledShape(int w, int h) {
}

void TextureOpShapeRect::renderOutlinedShape(int h, int w) {
    int x1 = (w * startX) >> 12;
    int x2 = (endX * w) >> 12;
    int y1 = (h * startY) >> 12;
    int y2 = (h * endY) >> 12;
    TextureOpShapeRasterizer::drawLine(outlineColor, y2, x1, y1, x2);
}

} // namespace rt4
