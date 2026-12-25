#include "rt4/TextureOpShapeLine.h"

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/IntUtils.h"
#include "rt4/TextureOpShape.h"
#include "rt4/TextureOpShapeRasterizer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<int> > TextureOpShapeLine::canvas;

TextureOpShapeLine::TextureOpShapeLine(int left, int top, int right, int bottom, int fillColor, int outlineColor, int lineWidth) : TextureOpShape(fillColor, outlineColor, lineWidth) {
    this->top = top;
    this->right = right;
    this->left = left;
    this->bottom = bottom;
}

TextureOpShapeLine::~TextureOpShapeLine() {
}

void TextureOpShapeLine::drawFramedRect(int lineWidth, int bottom, int fillColor, int outlineColor, int top, int right, int left) {
    if (TextureOpShapeRasterizer::clipLeft <= left && TextureOpShapeRasterizer::clipRight >= right && top >= TextureOpShapeRasterizer::clipTop && bottom <= TextureOpShapeRasterizer::clipBottom) {
        drawFramedRectUnclamped(outlineColor, top, bottom, fillColor, lineWidth, right, left);
    } else {
        drawFramedRectClipped(right, fillColor, bottom, lineWidth, outlineColor, top, left);
    }
}

void TextureOpShapeLine::drawFramedRectUnclamped(int outlineColor, int top, int bottom, int fillColor, int lineWidth, int right, int left) {
    int topBorderEnd = lineWidth + top;
    int innerLeft = lineWidth + left;
    int y = 0;
    for (y = top; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(canvas[y], left, right, outlineColor);
    }
    int bottomBorderStart = bottom - lineWidth;
    int innerRight = right - lineWidth;
    for (y = bottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(canvas[y], left, right, outlineColor);
    }
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<int> row = canvas[y];
        ArrayUtils::fillRange(row, left, innerLeft, outlineColor);
        ArrayUtils::fillRange(row, innerLeft, innerRight, fillColor);
        ArrayUtils::fillRange(row, innerRight, right, outlineColor);
    }
}

void TextureOpShapeLine::drawFramedRectClipped(int right, int fillColor, int bottom, int lineWidth, int outlineColor, int top, int left) {
    int clampedTop = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top, TextureOpShapeRasterizer::clipTop);
    int clampedBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom, TextureOpShapeRasterizer::clipTop);
    int clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, left, TextureOpShapeRasterizer::clipLeft);
    int clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right, TextureOpShapeRasterizer::clipLeft);
    int topBorderEnd = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, lineWidth + top, TextureOpShapeRasterizer::clipTop);
    int bottomBorderStart = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom - lineWidth, TextureOpShapeRasterizer::clipTop);
    int y = 0;
    for (y = clampedTop; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(canvas[y], clampedLeft, clampedRight, outlineColor);
    }
    for (y = clampedBottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(canvas[y], clampedLeft, clampedRight, outlineColor);
    }
    int innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, lineWidth + left, TextureOpShapeRasterizer::clipLeft);
    int innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right - lineWidth, TextureOpShapeRasterizer::clipLeft);
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<int> row = canvas[y];
        ArrayUtils::fillRange(row, clampedLeft, innerLeft, outlineColor);
        ArrayUtils::fillRange(row, innerLeft, innerRight, fillColor);
        ArrayUtils::fillRange(row, innerRight, clampedRight, outlineColor);
    }
}

void TextureOpShapeLine::fillSolidRect(int left, int color, int bottom, int right, int top) {
    if (left >= TextureOpShapeRasterizer::clipLeft && right <= TextureOpShapeRasterizer::clipRight && TextureOpShapeRasterizer::clipTop <= top && TextureOpShapeRasterizer::clipBottom >= bottom) {
        fillSolidRectUnclamped(bottom, right, top, left, color);
    } else {
        fillSolidRectClipped(color, right, top, left, bottom);
    }
}

void TextureOpShapeLine::fillSolidRectUnclamped(int bottom, int right, int top, int left, int color) {
    for (int y = top; y <= bottom; y++) {
        ArrayUtils::fillRange(canvas[y], left, right, color);
    }
}

void TextureOpShapeLine::fillSolidRectClipped(int color, int right, int top, int left, int bottom) {
    int clampedTop = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top, TextureOpShapeRasterizer::clipTop);
    int clampedBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom, TextureOpShapeRasterizer::clipTop);
    int clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, left, TextureOpShapeRasterizer::clipLeft);
    int clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right, TextureOpShapeRasterizer::clipLeft);
    for (int y = clampedTop; y <= clampedBottom; y++) {
        ArrayUtils::fillRange(canvas[y], clampedLeft, clampedRight, color);
    }
}

jvm::Ref<TextureOpShapeLine> TextureOpShapeLine::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeLine> { int seq1 = buf->g2b(); int seq2 = buf->g2b(); int seq3 = buf->g2b(); int seq4 = buf->g2b(); int seq5 = buf->g3(); int seq6 = buf->g3(); return jvm::jnew<TextureOpShapeLine>(seq1, seq2, seq3, seq4, seq5, seq6, buf->g1()); }();
}

void TextureOpShapeLine::fillCircle(int cx, int radius, int color, int cy) {
    int x = 0;
    ArrayUtils::fillRange(canvas[cy], cx - radius, cx - -radius, color);
    int err = -radius;
    int y = radius;
    int delta = -1;
    while (x < y) {
        x++;
        delta += 2;
        err += delta;
        if (err >= 0) {
            y--;
            err -= y << 1;
            jvm::JArray<int> rowTop = canvas[cy + y];
            jvm::JArray<int> rowBottom = canvas[cy - y];
            int xRight = cx + x;
            int xLeft = cx - x;
            ArrayUtils::fillRange(rowTop, xLeft, xRight, color);
            ArrayUtils::fillRange(rowBottom, xLeft, xRight, color);
        }
        int yRight = y + cx;
        int yLeft = cx - y;
        jvm::JArray<int> rowPlus = canvas[cy + x];
        jvm::JArray<int> rowMinus = canvas[cy - x];
        ArrayUtils::fillRange(rowPlus, yLeft, yRight, color);
        ArrayUtils::fillRange(rowMinus, yLeft, yRight, color);
    }
}

void TextureOpShapeLine::fillRange(int color, int row, int x2, int x1) {
    if (x1 <= x2) {
        ArrayUtils::fillRange(canvas[row], x1, x2, color);
    } else {
        ArrayUtils::fillRange(canvas[row], x2, x1, color);
    }
}

void TextureOpShapeLine::fillVerticalLine(int y1, int x, int y2, int color) {
    int y = 0;
    if (y1 <= y2) {
        for (y = y1; y < y2; y++) {
            canvas[y][x] = color;
        }
    } else {
        for (y = y2; y < y1; y++) {
            canvas[y][x] = color;
        }
    }
}

void TextureOpShapeLine::plotLine(int color, int y2, int y1, int x2, int x1) {
    int dy = y2 - y1;
    int dx = x2 - x1;
    if (dx == 0) {
        if (dy != 0) {
            fillVerticalLine(y1, x1, y2, color);
        }
    } else if (dy == 0) {
        fillRange(color, y1, x2, x1);
    } else {
        if (dy < 0) {
            dy = -dy;
        }
        if (dx < 0) {
            dx = -dx;
        }
        bool steep = dx < dy;
        int tmp = 0;
        int tmp2 = 0;
        if (steep) {
            tmp = x1;
            x1 = y1;
            tmp2 = x2;
            y1 = tmp;
            x2 = y2;
            y2 = tmp2;
        }
        if (x2 < x1) {
            tmp = x1;
            x1 = x2;
            x2 = tmp;
            tmp2 = y1;
            y1 = y2;
            y2 = tmp2;
        }
        tmp = y1;
        tmp2 = x2 - x1;
        int deltaY = y2 - y1;
        int error = -(tmp2 >> 1);
        int yStep = y2 <= y1 ? -1 : 1;
        if (deltaY < 0) {
            deltaY = -deltaY;
        }
        int i = 0;
        if (steep) {
            for (i = x1; i <= x2; i++) {
                canvas[i][tmp] = color;
                error += deltaY;
                if (error > 0) {
                    tmp += yStep;
                    error -= tmp2;
                }
            }
        } else {
            for (i = x1; i <= x2; i++) {
                error += deltaY;
                canvas[tmp][i] = color;
                if (error > 0) {
                    tmp += yStep;
                    error -= tmp2;
                }
            }
        }
    }
}

void TextureOpShapeLine::drawRectOutline(int color, int left, int top, int right, int bottom, int lineWidth) {
    if (TextureOpShapeRasterizer::clipLeft <= left && TextureOpShapeRasterizer::clipRight >= right && TextureOpShapeRasterizer::clipTop <= top && bottom <= TextureOpShapeRasterizer::clipBottom) {
        if (lineWidth == 1) {
            drawRectOutline1pxFast(color, right, top, bottom, left);
        } else {
            drawThickRectOutlineFast(right, top, color, bottom, lineWidth, left);
        }
    } else if (lineWidth == 1) {
        drawRectOutline1pxClipped(color, left, bottom, right, top);
    } else {
        drawThickRectOutlineClipped(bottom, lineWidth, right, left, color, top);
    }
}

void TextureOpShapeLine::drawRectOutline1pxFast(int color, int right, int top, int bottom, int left) {
    int topNext = top + 1;
    ArrayUtils::fillRange(canvas[top], left, right, color);
    int bottomPrev = bottom - 1;
    ArrayUtils::fillRange(canvas[bottom], left, right, color);
    for (int y = topNext; y <= bottomPrev; y++) {
        jvm::JArray<int> row = canvas[y];
        row[left] = row[right] = color;
    }
}

void TextureOpShapeLine::drawThickRectOutlineFast(int right, int top, int color, int bottom, int lineWidth, int left) {
    int topBorderEnd = lineWidth + top;
    int bottomBorderStart = bottom - lineWidth;
    int innerLeft = lineWidth + left;
    int y = 0;
    for (y = top; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(canvas[y], left, right, color);
    }
    for (y = bottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(canvas[y], left, right, color);
    }
    int innerRight = right - lineWidth;
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<int> row = canvas[y];
        ArrayUtils::fillRange(row, left, innerLeft, color);
        ArrayUtils::fillRange(row, innerRight, right, color);
    }
}

void TextureOpShapeLine::drawRectOutline1pxClipped(int color, int left, int bottom, int right, int top) {
    if ((top > TextureOpShapeRasterizer::clipBottom) || (bottom < TextureOpShapeRasterizer::clipTop)) {
        return;
    }
    bool leftVisible = false;
    if (TextureOpShapeRasterizer::clipLeft > left) {
        leftVisible = false;
        left = TextureOpShapeRasterizer::clipLeft;
    } else if (TextureOpShapeRasterizer::clipRight >= left) {
        leftVisible = true;
    } else {
        leftVisible = false;
        left = TextureOpShapeRasterizer::clipRight;
    }
    bool rightVisible = false;
    if (right < TextureOpShapeRasterizer::clipLeft) {
        right = TextureOpShapeRasterizer::clipLeft;
        rightVisible = false;
    } else if (right > TextureOpShapeRasterizer::clipRight) {
        right = TextureOpShapeRasterizer::clipRight;
        rightVisible = false;
    } else {
        rightVisible = true;
    }
    if (TextureOpShapeRasterizer::clipTop > top) {
        top = TextureOpShapeRasterizer::clipTop;
    } else {
        ArrayUtils::fillRange(canvas[top++], left, right, color);
    }
    if (bottom <= TextureOpShapeRasterizer::clipBottom) {
        ArrayUtils::fillRange(canvas[bottom--], left, right, color);
    } else {
        bottom = TextureOpShapeRasterizer::clipBottom;
    }
    int y = 0;
    if (leftVisible && rightVisible) {
        for (y = top; y <= bottom; y++) {
            jvm::JArray<int> row = canvas[y];
            row[left] = row[right] = color;
        }
    } else if (leftVisible) {
        for (y = top; y <= bottom; y++) {
            canvas[y][left] = color;
        }
    } else if (rightVisible) {
        for (y = top; y <= bottom; y++) {
            canvas[y][right] = color;
        }
    }
}

void TextureOpShapeLine::drawThickRectOutlineClipped(int bottom, int lineWidth, int right, int left, int color, int top) {
    int clampedTop = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top, TextureOpShapeRasterizer::clipTop);
    int clampedBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom, TextureOpShapeRasterizer::clipTop);
    int clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, left, TextureOpShapeRasterizer::clipLeft);
    int clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right, TextureOpShapeRasterizer::clipLeft);
    int topBorderEnd = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top + lineWidth, TextureOpShapeRasterizer::clipTop);
    int bottomBorderStart = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom - lineWidth, TextureOpShapeRasterizer::clipTop);
    int y = 0;
    for (y = clampedTop; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(canvas[y], clampedLeft, clampedRight, color);
    }
    for (y = clampedBottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(canvas[y], clampedLeft, clampedRight, color);
    }
    int innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, lineWidth + left, TextureOpShapeRasterizer::clipLeft);
    int innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right - lineWidth, TextureOpShapeRasterizer::clipLeft);
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<int> row = canvas[y];
        ArrayUtils::fillRange(row, clampedLeft, innerLeft, color);
        ArrayUtils::fillRange(row, innerRight, clampedRight, color);
    }
}

void TextureOpShapeLine::setCanvas(jvm::JArray<jvm::JArray<int> > data) {
    canvas = data;
}

void TextureOpShapeLine::renderOutlinedShape(int h, int w) {
    int r = (w * right) >> 12;
    int b = (bottom * h) >> 12;
    int l = (left * w) >> 12;
    int t = (top * h) >> 12;
    drawRectOutline(outlineColor, l, t, r, b, lineWidth);
}

void TextureOpShapeLine::renderFilledShape(int w, int h) {
    int l = (left * w) >> 12;
    int r = (w * right) >> 12;
    int t = (h * top) >> 12;
    int b = (h * bottom) >> 12;
    fillSolidRect(l, fillColor, b, r, t);
}

void TextureOpShapeLine::renderBorderedShape(int h, int w) {
    int l = (w * left) >> 12;
    int t = (top * h) >> 12;
    int r = (w * right) >> 12;
    int b = (bottom * h) >> 12;
    drawFramedRect(lineWidth, b, fillColor, outlineColor, t, r, l);
}

} // namespace rt4
