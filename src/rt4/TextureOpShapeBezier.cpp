// rt4/TextureOpShapeBezier.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpShapeBezier.h"

#include "rt4/Buffer.h"
#include "rt4/TextureOpShape.h"
#include "rt4/TextureOpShapeLine.h"
#include "rt4/TextureOpShapeRasterizer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpShapeBezier --------------------------------------------------

// client!re.<init> (IIIIIIIIII)V
TextureOpShapeBezier::TextureOpShapeBezier(jint startX, jint startY, jint controlX1, jint controlY2, jint controlX2, jint controlY1, jint endX, jint endY, jint outlineColor, jint lineWidth) : TextureOpShape(-1, outlineColor, lineWidth) {
    this->startY = startY;
    this->endX = endX;
    this->controlX2 = controlX2;
    this->startX = startX;
    this->endY = endY;
    this->controlY1 = controlY1;
    this->controlY2 = controlY2;
    this->controlX1 = controlX1;
}

TextureOpShapeBezier::~TextureOpShapeBezier() {
}

// client!bk.a (BLclient!wa;)Lclient!re;
jvm::Ref<TextureOpShapeBezier> TextureOpShapeBezier::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeBezier> { jint seq1 = buf->g2b(); jint seq2 = buf->g2b(); jint seq3 = buf->g2b(); jint seq4 = buf->g2b(); jint seq5 = buf->g2b(); jint seq6 = buf->g2b(); jint seq7 = buf->g2b(); jint seq8 = buf->g2b(); jint seq9 = buf->g3(); return jvm::jnew<TextureOpShapeBezier>(seq1, seq2, seq3, seq4, seq5, seq6, seq7, seq8, seq9, buf->g1()); }();
}

// client!oi.a (IIIIIIIIII)V
void TextureOpShapeBezier::drawCurve(jint cx1, jint ex, jint cy1, jint ey, jint sy, jint sx, jint cx2, jint cy2, jint color) {
    if (sx >= TextureOpShapeRasterizer::clipLeft && sx <= TextureOpShapeRasterizer::clipRight && cx1 >= TextureOpShapeRasterizer::clipLeft && cx1 <= TextureOpShapeRasterizer::clipRight && cx2 >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= cx2 && TextureOpShapeRasterizer::clipLeft <= ex && ex <= TextureOpShapeRasterizer::clipRight && TextureOpShapeRasterizer::clipTop <= sy && sy <= TextureOpShapeRasterizer::clipBottom && cy2 >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy2 && cy1 >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy1 && ey >= TextureOpShapeRasterizer::clipTop && ey <= TextureOpShapeRasterizer::clipBottom) {
        TextureOpShapeBezier::drawCurveFast(cy1, color, cy2, cx2, ex, ey, sy, cx1, sx);
    } else {
        TextureOpShapeBezier::drawCurveClipped(sx, cx1, cy2, color, ey, cy1, ex, cx2, sy);
    }
}

// client!cn.a (IIIIIIIIII)V
void TextureOpShapeBezier::drawCurveFast(jint cy1, jint color, jint cy2, jint cx2, jint ex, jint ey, jint sy, jint cx1, jint sx) {
    if (sx == cx1 && cy2 == sy && ex == cx2 && cy1 == ey) {
        TextureOpShapeLine::plotLine(color, ey, sy, ex, sx);
        return;
    }
    jint prevY = sy;
    jint prevX = sx;
    jint sx3 = sx * 3;
    jint sy3 = sy * 3;
    jint cx1_3 = cx1 * 3;
    jint cy2_3 = cy2 * 3;
    jint cx2_3 = cx2 * 3;
    jint cy1_3 = cy1 * 3;
    jint aX = ex + cx1_3 - cx2_3 - sx;
    jint aY = ey + cy2_3 - sy - cy1_3;
    jint bX = sx3 + cx2_3 - cx1_3 - cx1_3;
    jint bY = sy3 + cy1_3 - cy2_3 - cy2_3;
    jint cX = cx1_3 - sx3;
    jint cY = cy2_3 - sy3;
    for (jint t = 128; t <= 4096; t += 128) {
        jint tSq = (t * t) >> 12;
        jint tCube = (t * tSq) >> 12;
        jint aYtCube = aY * tCube;
        jint bXtSq = tSq * bX;
        jint aXtCube = aX * tCube;
        jint bYtSq = tSq * bY;
        jint cXt = cX * t;
        jint cYt = cY * t;
        jint curX = ((cXt + aXtCube + bXtSq) >> 12) + sx;
        jint curY = sy + ((cYt + aYtCube + bYtSq) >> 12);
        TextureOpShapeLine::plotLine(color, curY, prevY, curX, prevX);
        prevX = curX;
        prevY = curY;
    }
}

// client!nb.a (IIIIIIIIII)V
void TextureOpShapeBezier::drawCurveClipped(jint sx, jint cx1, jint cy2, jint color, jint ey, jint cy1, jint ex, jint cx2, jint sy) {
    if (sx == cx1 && sy == cy2 && cx2 == ex && ey == cy1) {
        TextureOpShapeRasterizer::drawLine(color, ey, sx, sy, ex);
        return;
    }
    jint prevX = sx;
    jint sy3 = sy * 3;
    jint sx3 = sx * 3;
    jint prevY = sy;
    jint cx1_3 = cx1 * 3;
    jint cy2_3 = cy2 * 3;
    jint cx2_3 = cx2 * 3;
    jint cy1_3 = cy1 * 3;
    jint aX = cx1_3 + ex - cx2_3 - sx;
    jint bX = cx2_3 + sx3 - cx1_3 - cx1_3;
    jint aY = cy2_3 + ey - cy1_3 - sy;
    jint bY = sy3 + cy1_3 - cy2_3 - cy2_3;
    jint cX = cx1_3 - sx3;
    jint cY = cy2_3 - sy3;
    for (jint t = 128; t <= 4096; t += 128) {
        jint tSq = (t * t) >> 12;
        jint tCube = (t * tSq) >> 12;
        jint bYtSq = bY * tSq;
        jint aYtCube = tCube * aY;
        jint bXtSq = tSq * bX;
        jint aXtCube = aX * tCube;
        jint cXt = cX * t;
        jint curX = sx + ((bXtSq + aXtCube + cXt) >> 12);
        jint cYt = t * cY;
        jint curY = sy + ((cYt + aYtCube + bYtSq) >> 12);
        TextureOpShapeRasterizer::drawLine(color, curY, prevX, prevY, curX);
        prevX = curX;
        prevY = curY;
    }
}

// client!re.a (IZI)V
void TextureOpShapeBezier::renderOutlinedShape(jint h, jint w) {
    jint sx = (w * this->startX) >> 12;
    jint cx1 = (w * this->controlX1) >> 12;
    jint cy2 = (this->controlY2 * h) >> 12;
    jint sy = (this->startY * h) >> 12;
    jint cx2 = (this->controlX2 * w) >> 12;
    jint cy1 = (h * this->controlY1) >> 12;
    jint ex = (this->endX * w) >> 12;
    jint ey = (h * this->endY) >> 12;
    TextureOpShapeBezier::drawCurve(cx1, ex, cy1, ey, sy, sx, cx2, cy2, this->outlineColor);
}

// client!re.c (III)V
void TextureOpShapeBezier::renderFilledShape(jint h, jint w) {
}

// client!re.a (III)V
void TextureOpShapeBezier::renderBorderedShape(jint h, jint w) {
}


} // namespace rt4
