// rt4/TextureOpShapeRect.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpShapeRect.h"

#include "rt4/Buffer.h"
#include "rt4/TextureOpShape.h"
#include "rt4/TextureOpShapeRasterizer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpShapeRect ----------------------------------------------------

// client!ci.<init> (IIIIII)V
TextureOpShapeRect::TextureOpShapeRect(jint startX, jint startY, jint endX, jint endY, jint outlineColor, jint lineWidth) : TextureOpShape(-1, outlineColor, lineWidth) {
    this->endY = endY;
    this->startY = startY;
    this->startX = startX;
    this->endX = endX;
}

TextureOpShapeRect::~TextureOpShapeRect() {
}

// client!al.a (ILclient!wa;)Lclient!ci;
jvm::Ref<TextureOpShapeRect> TextureOpShapeRect::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeRect> { jint seq1 = buf->g2b(); jint seq2 = buf->g2b(); jint seq3 = buf->g2b(); jint seq4 = buf->g2b(); jint seq5 = buf->g3(); return jvm::jnew<TextureOpShapeRect>(seq1, seq2, seq3, seq4, seq5, buf->g1()); }();
}

// client!ci.a (III)V
void TextureOpShapeRect::renderBorderedShape(jint h, jint w) {
}

// client!ci.c (III)V
void TextureOpShapeRect::renderFilledShape(jint w, jint h) {
}

// client!ci.a (IZI)V
void TextureOpShapeRect::renderOutlinedShape(jint h, jint w) {
    jint x1 = (w * this->startX) >> 12;
    jint x2 = (this->endX * w) >> 12;
    jint y1 = (h * this->startY) >> 12;
    jint y2 = (h * this->endY) >> 12;
    TextureOpShapeRasterizer::drawLine(this->outlineColor, y2, x1, y1, x2);
}


} // namespace rt4
