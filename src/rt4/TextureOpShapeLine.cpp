// rt4/TextureOpShapeLine.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpShapeLine ----------------------------------------------------

jvm::JArray<jvm::JArray<jint> > TextureOpShapeLine::canvas;

// client!ta.<init> (IIIIIII)V
TextureOpShapeLine::TextureOpShapeLine(jint left, jint top, jint right, jint bottom, jint fillColor, jint outlineColor, jint lineWidth) : TextureOpShape(fillColor, outlineColor, lineWidth) {
    this->top = top;
    this->right = right;
    this->left = left;
    this->bottom = bottom;
}

TextureOpShapeLine::~TextureOpShapeLine() {
}

// client!bl.a (IIIIIIII)V
void TextureOpShapeLine::drawFramedRect(jint lineWidth, jint bottom, jint fillColor, jint outlineColor, jint top, jint right, jint left) {
    if (TextureOpShapeRasterizer::clipLeft <= left && TextureOpShapeRasterizer::clipRight >= right && top >= TextureOpShapeRasterizer::clipTop && bottom <= TextureOpShapeRasterizer::clipBottom) {
        TextureOpShapeLine::drawFramedRectUnclamped(outlineColor, top, bottom, fillColor, lineWidth, right, left);
    } else {
        TextureOpShapeLine::drawFramedRectClipped(right, fillColor, bottom, lineWidth, outlineColor, top, left);
    }
}

// client!mc.a (IIIIIIII)V
void TextureOpShapeLine::drawFramedRectUnclamped(jint outlineColor, jint top, jint bottom, jint fillColor, jint lineWidth, jint right, jint left) {
    jint topBorderEnd = lineWidth + top;
    jint innerLeft = lineWidth + left;
    jint y = 0;
    for (y = top; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], left, right, outlineColor);
    }
    jint bottomBorderStart = bottom - lineWidth;
    jint innerRight = right - lineWidth;
    for (y = bottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], left, right, outlineColor);
    }
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<jint> row = TextureOpShapeLine::canvas[y];
        ArrayUtils::fillRange(row, left, innerLeft, outlineColor);
        ArrayUtils::fillRange(row, innerLeft, innerRight, fillColor);
        ArrayUtils::fillRange(row, innerRight, right, outlineColor);
    }
}

// client!tl.a (IIIIIIII)V
void TextureOpShapeLine::drawFramedRectClipped(jint right, jint fillColor, jint bottom, jint lineWidth, jint outlineColor, jint top, jint left) {
    jint clampedTop = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top, TextureOpShapeRasterizer::clipTop);
    jint clampedBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom, TextureOpShapeRasterizer::clipTop);
    jint clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, left, TextureOpShapeRasterizer::clipLeft);
    jint clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right, TextureOpShapeRasterizer::clipLeft);
    jint topBorderEnd = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, lineWidth + top, TextureOpShapeRasterizer::clipTop);
    jint bottomBorderStart = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom - lineWidth, TextureOpShapeRasterizer::clipTop);
    jint y = 0;
    for (y = clampedTop; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], clampedLeft, clampedRight, outlineColor);
    }
    for (y = clampedBottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], clampedLeft, clampedRight, outlineColor);
    }
    jint innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, lineWidth + left, TextureOpShapeRasterizer::clipLeft);
    jint innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right - lineWidth, TextureOpShapeRasterizer::clipLeft);
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<jint> row = TextureOpShapeLine::canvas[y];
        ArrayUtils::fillRange(row, clampedLeft, innerLeft, outlineColor);
        ArrayUtils::fillRange(row, innerLeft, innerRight, fillColor);
        ArrayUtils::fillRange(row, innerRight, clampedRight, outlineColor);
    }
}

// client!sj.a (IIBIII)V
void TextureOpShapeLine::fillSolidRect(jint left, jint color, jint bottom, jint right, jint top) {
    if (left >= TextureOpShapeRasterizer::clipLeft && right <= TextureOpShapeRasterizer::clipRight && TextureOpShapeRasterizer::clipTop <= top && TextureOpShapeRasterizer::clipBottom >= bottom) {
        TextureOpShapeLine::fillSolidRectUnclamped(bottom, right, top, left, color);
    } else {
        TextureOpShapeLine::fillSolidRectClipped(color, right, top, left, bottom);
    }
}

// client!ob.a (IIIIII)V
void TextureOpShapeLine::fillSolidRectUnclamped(jint bottom, jint right, jint top, jint left, jint color) {
    for (jint y = top; y <= bottom; y++) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], left, right, color);
    }
}

// client!n.a (IIIIII)V
void TextureOpShapeLine::fillSolidRectClipped(jint color, jint right, jint top, jint left, jint bottom) {
    jint clampedTop = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top, TextureOpShapeRasterizer::clipTop);
    jint clampedBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom, TextureOpShapeRasterizer::clipTop);
    jint clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, left, TextureOpShapeRasterizer::clipLeft);
    jint clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right, TextureOpShapeRasterizer::clipLeft);
    for (jint y = clampedTop; y <= clampedBottom; y++) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], clampedLeft, clampedRight, color);
    }
}

// client!mf.a (BLclient!wa;)Lclient!ta;
jvm::Ref<TextureOpShapeLine> TextureOpShapeLine::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeLine> { jint seq1 = buf->g2b(); jint seq2 = buf->g2b(); jint seq3 = buf->g2b(); jint seq4 = buf->g2b(); jint seq5 = buf->g3(); jint seq6 = buf->g3(); return jvm::jnew<TextureOpShapeLine>(seq1, seq2, seq3, seq4, seq5, seq6, buf->g1()); }();
}

// client!dm.a (IBIII)V
void TextureOpShapeLine::fillCircle(jint cx, jint radius, jint color, jint cy) {
    jint x = 0;
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], cx - radius, cx - -radius, color);
    jint err = -radius;
    jint y = radius;
    jint delta = -1;
    while (x < y) {
        x++;
        delta += 2;
        err += delta;
        if (err >= 0) {
            y--;
            err -= y << 1;
            jvm::JArray<jint> rowTop = TextureOpShapeLine::canvas[cy + y];
            jvm::JArray<jint> rowBottom = TextureOpShapeLine::canvas[cy - y];
            jint xRight = cx + x;
            jint xLeft = cx - x;
            ArrayUtils::fillRange(rowTop, xLeft, xRight, color);
            ArrayUtils::fillRange(rowBottom, xLeft, xRight, color);
        }
        jint yRight = y + cx;
        jint yLeft = cx - y;
        jvm::JArray<jint> rowPlus = TextureOpShapeLine::canvas[cy + x];
        jvm::JArray<jint> rowMinus = TextureOpShapeLine::canvas[cy - x];
        ArrayUtils::fillRange(rowPlus, yLeft, yRight, color);
        ArrayUtils::fillRange(rowMinus, yLeft, yRight, color);
    }
}

// client!sa.a (IIIBI)V
void TextureOpShapeLine::fillRange(jint color, jint row, jint x2, jint x1) {
    if (x1 <= x2) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[row], x1, x2, color);
    } else {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[row], x2, x1, color);
    }
}

// client!hm.a (IIIII)V
void TextureOpShapeLine::fillVerticalLine(jint y1, jint x, jint y2, jint color) {
    jint y = 0;
    if (y1 <= y2) {
        for (y = y1; y < y2; y++) {
            TextureOpShapeLine::canvas[y][x] = color;
        }
    } else {
        for (y = y2; y < y1; y++) {
            TextureOpShapeLine::canvas[y][x] = color;
        }
    }
}

// client!th.a (BIIIII)V
void TextureOpShapeLine::plotLine(jint color, jint y2, jint y1, jint x2, jint x1) {
    jint dy = y2 - y1;
    jint dx = x2 - x1;
    if (dx == 0) {
        if (dy != 0) {
            TextureOpShapeLine::fillVerticalLine(y1, x1, y2, color);
        }
    } else if (dy == 0) {
        TextureOpShapeLine::fillRange(color, y1, x2, x1);
    } else {
        if (dy < 0) {
            dy = -dy;
        }
        if (dx < 0) {
            dx = -dx;
        }
        jboolean steep = dx < dy;
        jint tmp = 0;
        jint tmp2 = 0;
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
        jint deltaY = y2 - y1;
        jint error = -(tmp2 >> 1);
        jint yStep = y2 <= y1 ? -1 : 1;
        if (deltaY < 0) {
            deltaY = -deltaY;
        }
        jint i = 0;
        if (steep) {
            for (i = x1; i <= x2; i++) {
                TextureOpShapeLine::canvas[i][tmp] = color;
                error += deltaY;
                if (error > 0) {
                    tmp += yStep;
                    error -= tmp2;
                }
            }
        } else {
            for (i = x1; i <= x2; i++) {
                error += deltaY;
                TextureOpShapeLine::canvas[tmp][i] = color;
                if (error > 0) {
                    tmp += yStep;
                    error -= tmp2;
                }
            }
        }
    }
}

// client!ub.a (IIIIIII)V
void TextureOpShapeLine::drawRectOutline(jint color, jint left, jint top, jint right, jint bottom, jint lineWidth) {
    if (TextureOpShapeRasterizer::clipLeft <= left && TextureOpShapeRasterizer::clipRight >= right && TextureOpShapeRasterizer::clipTop <= top && bottom <= TextureOpShapeRasterizer::clipBottom) {
        if (lineWidth == 1) {
            TextureOpShapeLine::drawRectOutline1pxFast(color, right, top, bottom, left);
        } else {
            TextureOpShapeLine::drawThickRectOutlineFast(right, top, color, bottom, lineWidth, left);
        }
    } else if (lineWidth == 1) {
        TextureOpShapeLine::drawRectOutline1pxClipped(color, left, bottom, right, top);
    } else {
        TextureOpShapeLine::drawThickRectOutlineClipped(bottom, lineWidth, right, left, color, top);
    }
}

// client!kh.a (IIIBII)V
void TextureOpShapeLine::drawRectOutline1pxFast(jint color, jint right, jint top, jint bottom, jint left) {
    jint topNext = top + 1;
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[top], left, right, color);
    jint bottomPrev = bottom - 1;
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[bottom], left, right, color);
    for (jint y = topNext; y <= bottomPrev; y++) {
        jvm::JArray<jint> row = TextureOpShapeLine::canvas[y];
        row[left] = row[right] = color;
    }
}

// client!ok.a (IIIIIII)V
void TextureOpShapeLine::drawThickRectOutlineFast(jint right, jint top, jint color, jint bottom, jint lineWidth, jint left) {
    jint topBorderEnd = lineWidth + top;
    jint bottomBorderStart = bottom - lineWidth;
    jint innerLeft = lineWidth + left;
    jint y = 0;
    for (y = top; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], left, right, color);
    }
    for (y = bottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], left, right, color);
    }
    jint innerRight = right - lineWidth;
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<jint> row = TextureOpShapeLine::canvas[y];
        ArrayUtils::fillRange(row, left, innerLeft, color);
        ArrayUtils::fillRange(row, innerRight, right, color);
    }
}

// client!nk.a (IIIIIB)V
void TextureOpShapeLine::drawRectOutline1pxClipped(jint color, jint left, jint bottom, jint right, jint top) {
    if ((top > TextureOpShapeRasterizer::clipBottom) || (bottom < TextureOpShapeRasterizer::clipTop)) {
        return;
    }
    jboolean leftVisible = false;
    if (TextureOpShapeRasterizer::clipLeft > left) {
        leftVisible = false;
        left = TextureOpShapeRasterizer::clipLeft;
    } else if (TextureOpShapeRasterizer::clipRight >= left) {
        leftVisible = true;
    } else {
        leftVisible = false;
        left = TextureOpShapeRasterizer::clipRight;
    }
    jboolean rightVisible = false;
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
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[top++], left, right, color);
    }
    if (bottom <= TextureOpShapeRasterizer::clipBottom) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[bottom--], left, right, color);
    } else {
        bottom = TextureOpShapeRasterizer::clipBottom;
    }
    jint y = 0;
    if (leftVisible && rightVisible) {
        for (y = top; y <= bottom; y++) {
            jvm::JArray<jint> row = TextureOpShapeLine::canvas[y];
            row[left] = row[right] = color;
        }
    } else if (leftVisible) {
        for (y = top; y <= bottom; y++) {
            TextureOpShapeLine::canvas[y][left] = color;
        }
    } else if (rightVisible) {
        for (y = top; y <= bottom; y++) {
            TextureOpShapeLine::canvas[y][right] = color;
        }
    }
}

// client!an.a (IIIIIII)V
void TextureOpShapeLine::drawThickRectOutlineClipped(jint bottom, jint lineWidth, jint right, jint left, jint color, jint top) {
    jint clampedTop = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top, TextureOpShapeRasterizer::clipTop);
    jint clampedBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom, TextureOpShapeRasterizer::clipTop);
    jint clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, left, TextureOpShapeRasterizer::clipLeft);
    jint clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right, TextureOpShapeRasterizer::clipLeft);
    jint topBorderEnd = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, top + lineWidth, TextureOpShapeRasterizer::clipTop);
    jint bottomBorderStart = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, bottom - lineWidth, TextureOpShapeRasterizer::clipTop);
    jint y = 0;
    for (y = clampedTop; y < topBorderEnd; y++) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], clampedLeft, clampedRight, color);
    }
    for (y = clampedBottom; y > bottomBorderStart; y--) {
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[y], clampedLeft, clampedRight, color);
    }
    jint innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, lineWidth + left, TextureOpShapeRasterizer::clipLeft);
    jint innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, right - lineWidth, TextureOpShapeRasterizer::clipLeft);
    for (y = topBorderEnd; y <= bottomBorderStart; y++) {
        jvm::JArray<jint> row = TextureOpShapeLine::canvas[y];
        ArrayUtils::fillRange(row, clampedLeft, innerLeft, color);
        ArrayUtils::fillRange(row, innerRight, clampedRight, color);
    }
}

// client!gg.a ([[IZ)V
void TextureOpShapeLine::setCanvas(jvm::JArray<jvm::JArray<jint> > data) {
    TextureOpShapeLine::canvas = data;
}

// client!ta.a (IZI)V
void TextureOpShapeLine::renderOutlinedShape(jint h, jint w) {
    jint r = (w * this->right) >> 12;
    jint b = (this->bottom * h) >> 12;
    jint l = (this->left * w) >> 12;
    jint t = (this->top * h) >> 12;
    TextureOpShapeLine::drawRectOutline(this->outlineColor, l, t, r, b, this->lineWidth);
}

// client!ta.c (III)V
void TextureOpShapeLine::renderFilledShape(jint w, jint h) {
    jint l = (this->left * w) >> 12;
    jint r = (w * this->right) >> 12;
    jint t = (h * this->top) >> 12;
    jint b = (h * this->bottom) >> 12;
    TextureOpShapeLine::fillSolidRect(l, this->fillColor, b, r, t);
}

// client!ta.a (III)V
void TextureOpShapeLine::renderBorderedShape(jint h, jint w) {
    jint l = (w * this->left) >> 12;
    jint t = (this->top * h) >> 12;
    jint r = (w * this->right) >> 12;
    jint b = (this->bottom * h) >> 12;
    TextureOpShapeLine::drawFramedRect(this->lineWidth, b, this->fillColor, this->outlineColor, t, r, l);
}


} // namespace rt4
