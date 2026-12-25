#include "graphics/ops/TextureOpShapeRect.h"

#include "core/Buffer.h"
#include "graphics/ops/TextureOpShape.h"
#include "graphics/ops/TextureOpShapeRasterizer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpShapeRect::TextureOpShapeRect(int startX, int startY, int endX, int endY, int outlineColor, int lineWidth) : TextureOpShape(-1, outlineColor, lineWidth) {
    this->endY = endY;
    this->startY = startY;
    this->startX = startX;
    this->endX = endX;
}

Ref<TextureOpShapeRect> TextureOpShapeRect::create(Ref<Buffer> buf) {
    int startX = buf->g2b();
    int startY = buf->g2b();
    int endX = buf->g2b();
    int endY = buf->g2b();
    int outlineColor = buf->g3();
    int lineWidth = buf->g1();
    return makeRef<TextureOpShapeRect>(startX, startY, endX, endY, outlineColor, lineWidth);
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
