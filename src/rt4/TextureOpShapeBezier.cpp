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

TextureOpShapeBezier::TextureOpShapeBezier(int startX, int startY, int controlX1, int controlY2, int controlX2, int controlY1, int endX, int endY, int outlineColor, int lineWidth) : TextureOpShape(-1, outlineColor, lineWidth) {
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

jvm::Ref<TextureOpShapeBezier> TextureOpShapeBezier::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeBezier> { int seq1 = buf->g2b(); int seq2 = buf->g2b(); int seq3 = buf->g2b(); int seq4 = buf->g2b(); int seq5 = buf->g2b(); int seq6 = buf->g2b(); int seq7 = buf->g2b(); int seq8 = buf->g2b(); int seq9 = buf->g3(); return jvm::jnew<TextureOpShapeBezier>(seq1, seq2, seq3, seq4, seq5, seq6, seq7, seq8, seq9, buf->g1()); }();
}

void TextureOpShapeBezier::drawCurve(int cx1, int ex, int cy1, int ey, int sy, int sx, int cx2, int cy2, int color) {
    if (sx >= TextureOpShapeRasterizer::clipLeft && sx <= TextureOpShapeRasterizer::clipRight && cx1 >= TextureOpShapeRasterizer::clipLeft && cx1 <= TextureOpShapeRasterizer::clipRight && cx2 >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= cx2 && TextureOpShapeRasterizer::clipLeft <= ex && ex <= TextureOpShapeRasterizer::clipRight && TextureOpShapeRasterizer::clipTop <= sy && sy <= TextureOpShapeRasterizer::clipBottom && cy2 >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy2 && cy1 >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy1 && ey >= TextureOpShapeRasterizer::clipTop && ey <= TextureOpShapeRasterizer::clipBottom) {
        drawCurveFast(cy1, color, cy2, cx2, ex, ey, sy, cx1, sx);
    } else {
        drawCurveClipped(sx, cx1, cy2, color, ey, cy1, ex, cx2, sy);
    }
}

void TextureOpShapeBezier::drawCurveFast(int cy1, int color, int cy2, int cx2, int ex, int ey, int sy, int cx1, int sx) {
    if (sx == cx1 && cy2 == sy && ex == cx2 && cy1 == ey) {
        TextureOpShapeLine::plotLine(color, ey, sy, ex, sx);
        return;
    }
    int prevY = sy;
    int prevX = sx;
    int sx3 = sx * 3;
    int sy3 = sy * 3;
    int cx1_3 = cx1 * 3;
    int cy2_3 = cy2 * 3;
    int cx2_3 = cx2 * 3;
    int cy1_3 = cy1 * 3;
    int aX = ex + cx1_3 - cx2_3 - sx;
    int aY = ey + cy2_3 - sy - cy1_3;
    int bX = sx3 + cx2_3 - cx1_3 - cx1_3;
    int bY = sy3 + cy1_3 - cy2_3 - cy2_3;
    int cX = cx1_3 - sx3;
    int cY = cy2_3 - sy3;
    for (int t = 128; t <= 4096; t += 128) {
        int tSq = (t * t) >> 12;
        int tCube = (t * tSq) >> 12;
        int aYtCube = aY * tCube;
        int bXtSq = tSq * bX;
        int aXtCube = aX * tCube;
        int bYtSq = tSq * bY;
        int cXt = cX * t;
        int cYt = cY * t;
        int curX = ((cXt + aXtCube + bXtSq) >> 12) + sx;
        int curY = sy + ((cYt + aYtCube + bYtSq) >> 12);
        TextureOpShapeLine::plotLine(color, curY, prevY, curX, prevX);
        prevX = curX;
        prevY = curY;
    }
}

void TextureOpShapeBezier::drawCurveClipped(int sx, int cx1, int cy2, int color, int ey, int cy1, int ex, int cx2, int sy) {
    if (sx == cx1 && sy == cy2 && cx2 == ex && ey == cy1) {
        TextureOpShapeRasterizer::drawLine(color, ey, sx, sy, ex);
        return;
    }
    int prevX = sx;
    int sy3 = sy * 3;
    int sx3 = sx * 3;
    int prevY = sy;
    int cx1_3 = cx1 * 3;
    int cy2_3 = cy2 * 3;
    int cx2_3 = cx2 * 3;
    int cy1_3 = cy1 * 3;
    int aX = cx1_3 + ex - cx2_3 - sx;
    int bX = cx2_3 + sx3 - cx1_3 - cx1_3;
    int aY = cy2_3 + ey - cy1_3 - sy;
    int bY = sy3 + cy1_3 - cy2_3 - cy2_3;
    int cX = cx1_3 - sx3;
    int cY = cy2_3 - sy3;
    for (int t = 128; t <= 4096; t += 128) {
        int tSq = (t * t) >> 12;
        int tCube = (t * tSq) >> 12;
        int bYtSq = bY * tSq;
        int aYtCube = tCube * aY;
        int bXtSq = tSq * bX;
        int aXtCube = aX * tCube;
        int cXt = cX * t;
        int curX = sx + ((bXtSq + aXtCube + cXt) >> 12);
        int cYt = t * cY;
        int curY = sy + ((cYt + aYtCube + bYtSq) >> 12);
        TextureOpShapeRasterizer::drawLine(color, curY, prevX, prevY, curX);
        prevX = curX;
        prevY = curY;
    }
}

void TextureOpShapeBezier::renderOutlinedShape(int h, int w) {
    int sx = (w * startX) >> 12;
    int cx1 = (w * controlX1) >> 12;
    int cy2 = (controlY2 * h) >> 12;
    int sy = (startY * h) >> 12;
    int cx2 = (controlX2 * w) >> 12;
    int cy1 = (h * controlY1) >> 12;
    int ex = (endX * w) >> 12;
    int ey = (h * endY) >> 12;
    drawCurve(cx1, ex, cy1, ey, sy, sx, cx2, cy2, outlineColor);
}

void TextureOpShapeBezier::renderFilledShape(int h, int w) {
}

void TextureOpShapeBezier::renderBorderedShape(int h, int w) {
}

} // namespace rt4
