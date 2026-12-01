// rt4/TextureOpShapeEllipse.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpShapeEllipse.h"

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/IntUtils.h"
#include "rt4/TextureOpShape.h"
#include "rt4/TextureOpShapeLine.h"
#include "rt4/TextureOpShapeRasterizer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpShapeEllipse -------------------------------------------------

jvm::JArray<jint> TextureOpShapeEllipse::scratchBuffer;

// client!kc.<init> (IIIIIII)V
TextureOpShapeEllipse::TextureOpShapeEllipse(jint centerX, jint centerY, jint radiusX, jint radiusY, jint fillColor, jint outlineColor, jint lineWidth) : TextureOpShape(fillColor, outlineColor, lineWidth) {
    this->radiusY = radiusY;
    this->centerX = centerX;
    this->centerY = centerY;
    this->radiusX = radiusX;
}

TextureOpShapeEllipse::~TextureOpShapeEllipse() {
}

// client!kl.a (Lclient!wa;B)Lclient!kc;
jvm::Ref<TextureOpShapeEllipse> TextureOpShapeEllipse::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeEllipse> { jint seq1 = buf->g2b(); jint seq2 = buf->g2b(); jint seq3 = buf->g2b(); jint seq4 = buf->g2b(); jint seq5 = buf->g3(); jint seq6 = buf->g3(); return jvm::jnew<TextureOpShapeEllipse>(seq1, seq2, seq3, seq4, seq5, seq6, buf->g1()); }();
}

// client!fn.a (ZIIIIIII)V
void TextureOpShapeEllipse::drawEllipseBordered(jint borderWidth, jint cx, jint cy, jint ry, jint borderColor, jint fillColor, jint rx) {
    if (ry == rx) {
        TextureOpShapeEllipse::drawCircleBordered(borderWidth, cy, fillColor, rx, cx, borderColor);
    } else if (cx - rx >= TextureOpShapeRasterizer::clipLeft && rx + cx <= TextureOpShapeRasterizer::clipRight && TextureOpShapeRasterizer::clipTop <= cy - ry && TextureOpShapeRasterizer::clipBottom >= cy + ry) {
        TextureOpShapeEllipse::drawEllipseBorderedFast(fillColor, cx, cy, borderColor, rx, ry, borderWidth);
    } else {
        TextureOpShapeRasterizer::drawEllipseBorderedClipped(rx, fillColor, borderColor, borderWidth, cy, cx, ry);
    }
}

// client!wb.a (IIIIIIII)V
void TextureOpShapeEllipse::drawEllipseBorderedFast(jint fillColor, jint cx, jint cy, jint borderColor, jint rx, jint ry, jint borderWidth) {
    jint outerX = 0;
    jint y = ry;
    jint innerX = 0;
    jint innerRx = rx - borderWidth;
    jint rxSq = rx * rx;
    jint innerRy = ry - borderWidth;
    jint rySq = ry * ry;
    jint innerRySq = innerRy * innerRy;
    jint rySq2 = rySq << 1;
    jint rxSq2 = rxSq << 1;
    jint innerRySq2 = innerRySq << 1;
    jint innerRxSq = innerRx * innerRx;
    jint innerRxSq2 = innerRxSq << 1;
    jint ry2 = ry << 1;
    jint innerRy2 = innerRy << 1;
    jint outerErr2 = rySq - (ry2 - 1) * rxSq2;
    jint innerErr1 = innerRxSq * (1 - innerRy2) + innerRySq2;
    jint outerErr1 = (1 - ry2) * rxSq + rySq2;
    jint rxSq4 = rxSq << 2;
    jint innerErr2 = innerRySq - innerRxSq2 * (innerRy2 - 1);
    jint innerRxSq4 = innerRxSq << 2;
    jint rySq4 = rySq << 2;
    jint innerRySq4 = innerRySq << 2;
    jint outerDec1 = (ry2 - 3) * rxSq2;
    jint outerInc1 = rySq2 * 3;
    jint innerDec1 = (innerRy2 - 3) * innerRxSq2;
    jint innerInc1 = innerRySq2 * 3;
    jint outerInc2 = rySq4;
    jint innerInc2 = innerRySq4;
    jint innerDec2 = (innerRy - 1) * innerRxSq4;
    jint outerDec2 = (ry - 1) * rxSq4;
    jvm::JArray<jint> centerRow = TextureOpShapeLine::canvas[cy];
    ArrayUtils::fillRange(centerRow, cx - rx, -innerRx + cx, borderColor);
    ArrayUtils::fillRange(centerRow, cx - innerRx, cx - -innerRx, fillColor);
    ArrayUtils::fillRange(centerRow, cx + innerRx, rx + cx, borderColor);
    while (y > 0) {
        if (outerErr1 < 0) {
            while (outerErr1 < 0) {
                outerErr2 += outerInc2;
                outerErr1 += outerInc1;
                outerX++;
                outerInc2 += rySq4;
                outerInc1 += rySq4;
            }
        }
        if (outerErr2 < 0) {
            outerErr1 += outerInc1;
            outerX++;
            outerInc1 += rySq4;
            outerErr2 += outerInc2;
            outerInc2 += rySq4;
        }
        jboolean hasInner = y <= innerRy;
        if (hasInner) {
            if (innerErr1 < 0) {
                while (innerErr1 < 0) {
                    innerErr1 += innerInc1;
                    innerInc1 += innerRySq4;
                    innerX++;
                    innerErr2 += innerInc2;
                    innerInc2 += innerRySq4;
                }
            }
            if (innerErr2 < 0) {
                innerErr1 += innerInc1;
                innerX++;
                innerInc1 += innerRySq4;
                innerErr2 += innerInc2;
                innerInc2 += innerRySq4;
            }
            innerErr2 += -innerDec1;
            innerDec1 -= innerRxSq4;
            innerErr1 += -innerDec2;
            innerDec2 -= innerRxSq4;
        }
        outerErr1 += -outerDec2;
        outerErr2 += -outerDec1;
        outerDec1 -= rxSq4;
        y--;
        jint yTop = cy - y;
        jint xRight = outerX + cx;
        outerDec2 -= rxSq4;
        jint yBottom = y + cy;
        jint xLeft = cx - outerX;
        if (hasInner) {
            jint innerRight = cx + innerX;
            jint innerLeft = cx - innerX;
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], xLeft, innerLeft, borderColor);
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], innerLeft, innerRight, fillColor);
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], innerRight, xRight, borderColor);
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], xLeft, innerLeft, borderColor);
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], innerLeft, innerRight, fillColor);
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], innerRight, xRight, borderColor);
        } else {
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], xLeft, xRight, borderColor);
            ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], xLeft, xRight, borderColor);
        }
    }
}

// client!ma.a (IIBIIII)V
void TextureOpShapeEllipse::drawCircleBordered(jint borderWidth, jint cy, jint fillColor, jint radius, jint cx, jint borderColor) {
    if (cx - radius >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= cx + radius && TextureOpShapeRasterizer::clipTop <= cy - radius && TextureOpShapeRasterizer::clipBottom >= radius + cy) {
        TextureOpShapeEllipse::drawCircleBorderedFast(borderColor, borderWidth, cy, fillColor, radius, cx);
    } else {
        TextureOpShapeEllipse::drawCircleBorderedClipped(fillColor, cy, radius, borderColor, borderWidth, cx);
    }
}

// client!aj.a (IIIZIII)V
void TextureOpShapeEllipse::drawCircleBorderedFast(jint borderColor, jint borderWidth, jint cy, jint fillColor, jint radius, jint cx) {
    TextureOpShapeEllipse::ensureScratchBufferCapacity(radius);
    jint innerRadius = radius - borderWidth;
    jint x = 0;
    if (innerRadius < 0) {
        innerRadius = 0;
    }
    jint outerErr = -radius;
    jint outerY = radius;
    jint innerY = innerRadius;
    jint innerErr = -innerRadius;
    jint innerStep = -1;
    jvm::JArray<jint> centerRow = TextureOpShapeLine::canvas[cy];
    jint rightInnerEdge = cx + innerRadius;
    jint outerStep = -1;
    jint leftInnerEdge = cx - innerRadius;
    ArrayUtils::fillRange(centerRow, cx - radius, leftInnerEdge, borderColor);
    ArrayUtils::fillRange(centerRow, leftInnerEdge, rightInnerEdge, fillColor);
    ArrayUtils::fillRange(centerRow, rightInnerEdge, cx + radius, borderColor);
    while (x < outerY) {
        innerStep += 2;
        innerErr += innerStep;
        if (innerErr >= 0 && innerY >= 1) {
            TextureOpShapeEllipse::scratchBuffer[innerY] = x;
            innerY--;
            innerErr -= innerY << 1;
        }
        x++;
        outerStep += 2;
        outerErr += outerStep;
        jvm::JArray<jint> rowA;
        jvm::JArray<jint> rowB;
        jint innerXAtY = 0;
        jint outerRight = 0;
        jint outerLeft = 0;
        jint innerRight = 0;
        jint innerLeft = 0;
        if (outerErr >= 0) {
            outerY--;
            outerErr -= outerY << 1;
            if (innerRadius > outerY) {
                rowA = TextureOpShapeLine::canvas[outerY + cy];
                rowB = TextureOpShapeLine::canvas[cy - outerY];
                outerLeft = cx - x;
                outerRight = x + cx;
                innerXAtY = TextureOpShapeEllipse::scratchBuffer[outerY];
                innerLeft = cx - innerXAtY;
                innerRight = innerXAtY + cx;
                ArrayUtils::fillRange(rowA, outerLeft, innerLeft, borderColor);
                ArrayUtils::fillRange(rowA, innerLeft, innerRight, fillColor);
                ArrayUtils::fillRange(rowA, innerRight, outerRight, borderColor);
                ArrayUtils::fillRange(rowB, outerLeft, innerLeft, borderColor);
                ArrayUtils::fillRange(rowB, innerLeft, innerRight, fillColor);
                ArrayUtils::fillRange(rowB, innerRight, outerRight, borderColor);
            } else {
                rowA = TextureOpShapeLine::canvas[cy + outerY];
                rowB = TextureOpShapeLine::canvas[cy - outerY];
                innerXAtY = x + cx;
                outerRight = cx - x;
                ArrayUtils::fillRange(rowA, outerRight, innerXAtY, borderColor);
                ArrayUtils::fillRange(rowB, outerRight, innerXAtY, borderColor);
            }
        }
        rowA = TextureOpShapeLine::canvas[cy + x];
        rowB = TextureOpShapeLine::canvas[cy - x];
        innerXAtY = outerY + cx;
        outerRight = cx - outerY;
        if (innerRadius <= x) {
            ArrayUtils::fillRange(rowA, outerRight, innerXAtY, borderColor);
            ArrayUtils::fillRange(rowB, outerRight, innerXAtY, borderColor);
        } else {
            outerLeft = x <= innerY ? innerY : TextureOpShapeEllipse::scratchBuffer[x];
            innerRight = outerLeft + cx;
            innerLeft = cx - outerLeft;
            ArrayUtils::fillRange(rowA, outerRight, innerLeft, borderColor);
            ArrayUtils::fillRange(rowA, innerLeft, innerRight, fillColor);
            ArrayUtils::fillRange(rowA, innerRight, innerXAtY, borderColor);
            ArrayUtils::fillRange(rowB, outerRight, innerLeft, borderColor);
            ArrayUtils::fillRange(rowB, innerLeft, innerRight, fillColor);
            ArrayUtils::fillRange(rowB, innerRight, innerXAtY, borderColor);
        }
    }
}

// client!wl.a (IBIIIII)V
void TextureOpShapeEllipse::drawCircleBorderedClipped(jint fillColor, jint cy, jint radius, jint borderColor, jint borderWidth, jint cx) {
    jint innerRadius = radius - borderWidth;
    TextureOpShapeEllipse::ensureScratchBufferCapacity(radius);
    jint x = 0;
    if (innerRadius < 0) {
        innerRadius = 0;
    }
    jint outerY = radius;
    jint outerErr = -radius;
    jint innerErr = -innerRadius;
    jint innerY = innerRadius;
    jint outerStep = -1;
    jint yBottom = 0;
    jint xRight = 0;
    jint xLeft = 0;
    jint xInner = 0;
    if (cy >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy) {
        jvm::JArray<jint> centerRow = TextureOpShapeLine::canvas[cy];
        yBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - radius, TextureOpShapeRasterizer::clipLeft);
        xRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, radius + cx, TextureOpShapeRasterizer::clipLeft);
        xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - innerRadius, TextureOpShapeRasterizer::clipLeft);
        xInner = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + innerRadius, TextureOpShapeRasterizer::clipLeft);
        ArrayUtils::fillRange(centerRow, yBottom, xLeft, borderColor);
        ArrayUtils::fillRange(centerRow, xLeft, xInner, fillColor);
        ArrayUtils::fillRange(centerRow, xInner, xRight, borderColor);
    }
    jint innerStep = -1;
    while (x < outerY) {
        outerStep += 2;
        innerStep += 2;
        innerErr += innerStep;
        outerErr += outerStep;
        if (innerErr >= 0 && innerY >= 1) {
            innerY--;
            TextureOpShapeEllipse::scratchBuffer[innerY] = x;
            innerErr -= innerY << 1;
        }
        x++;
        jint innerRight = 0;
        jint innerLeft = 0;
        jvm::JArray<jint> scanline;
        jint yTop = 0;
        if (outerErr >= 0) {
            outerY--;
            outerErr -= outerY << 1;
            yTop = cy - outerY;
            yBottom = cy + outerY;
            if (TextureOpShapeRasterizer::clipTop <= yBottom && TextureOpShapeRasterizer::clipBottom >= yTop) {
                if (outerY >= innerRadius) {
                    xRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, x + cx, TextureOpShapeRasterizer::clipLeft);
                    xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - x, TextureOpShapeRasterizer::clipLeft);
                    if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], xLeft, xRight, borderColor);
                    }
                    if (yTop >= TextureOpShapeRasterizer::clipTop) {
                        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], xLeft, xRight, borderColor);
                    }
                } else {
                    xRight = TextureOpShapeEllipse::scratchBuffer[outerY];
                    xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, x + cx, TextureOpShapeRasterizer::clipLeft);
                    xInner = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - x, TextureOpShapeRasterizer::clipLeft);
                    innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + xRight, TextureOpShapeRasterizer::clipLeft);
                    innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - xRight, TextureOpShapeRasterizer::clipLeft);
                    if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                        scanline = TextureOpShapeLine::canvas[yBottom];
                        ArrayUtils::fillRange(scanline, xInner, innerLeft, borderColor);
                        ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                        ArrayUtils::fillRange(scanline, innerRight, xLeft, borderColor);
                    }
                    if (yTop >= TextureOpShapeRasterizer::clipTop) {
                        scanline = TextureOpShapeLine::canvas[yTop];
                        ArrayUtils::fillRange(scanline, xInner, innerLeft, borderColor);
                        ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                        ArrayUtils::fillRange(scanline, innerRight, xLeft, borderColor);
                    }
                }
            }
        }
        yTop = cy - x;
        yBottom = cy + x;
        if (TextureOpShapeRasterizer::clipTop <= yBottom && TextureOpShapeRasterizer::clipBottom >= yTop) {
            xRight = cx + outerY;
            xLeft = cx - outerY;
            if (xRight >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= xLeft) {
                xRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, xRight, TextureOpShapeRasterizer::clipLeft);
                xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, xLeft, TextureOpShapeRasterizer::clipLeft);
                if (x < innerRadius) {
                    xInner = innerY >= x ? innerY : TextureOpShapeEllipse::scratchBuffer[x];
                    innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, xInner + cx, TextureOpShapeRasterizer::clipLeft);
                    innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - xInner, TextureOpShapeRasterizer::clipLeft);
                    if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                        scanline = TextureOpShapeLine::canvas[yBottom];
                        ArrayUtils::fillRange(scanline, xLeft, innerLeft, borderColor);
                        ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                        ArrayUtils::fillRange(scanline, innerRight, xRight, borderColor);
                    }
                    if (yTop >= TextureOpShapeRasterizer::clipTop) {
                        scanline = TextureOpShapeLine::canvas[yTop];
                        ArrayUtils::fillRange(scanline, xLeft, innerLeft, borderColor);
                        ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                        ArrayUtils::fillRange(scanline, innerRight, xRight, borderColor);
                    }
                } else {
                    if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], xLeft, xRight, borderColor);
                    }
                    if (yTop >= TextureOpShapeRasterizer::clipTop) {
                        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], xLeft, xRight, borderColor);
                    }
                }
            }
        }
    }
}

// client!ug.a (II)V
void TextureOpShapeEllipse::ensureScratchBufferCapacity(jint capacity) {
    if ((TextureOpShapeEllipse::scratchBuffer == nullptr) || (TextureOpShapeEllipse::scratchBuffer.length() < capacity)) {
        TextureOpShapeEllipse::scratchBuffer = jvm::JArray<jint>(capacity);
    }
}

// client!nb.a (IIIIII)V
void TextureOpShapeEllipse::fillEllipseSingleColor(jint color, jint ry, jint cx, jint cy, jint rx) {
    if (ry == rx) {
        TextureOpShapeEllipse::fillCircleSingleColor(rx, cx, color, cy);
    } else if (TextureOpShapeRasterizer::clipLeft <= cx - rx && cx + rx <= TextureOpShapeRasterizer::clipRight && cy - ry >= TextureOpShapeRasterizer::clipTop && cy + ry <= TextureOpShapeRasterizer::clipBottom) {
        TextureOpShapeEllipse::fillEllipseSingleColorFast(cy, cx, rx, ry, color);
    } else {
        TextureOpShapeEllipse::fillEllipseSingleColorClipped(color, ry, rx, cx, cy);
    }
}

// client!gi.a (IIIIB)V
void TextureOpShapeEllipse::fillCircleSingleColor(jint radius, jint cx, jint color, jint cy) {
    if (cx - radius >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= radius + cx && cy - radius >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= radius + cy) {
        TextureOpShapeLine::fillCircle(cx, radius, color, cy);
    } else {
        TextureOpShapeEllipse::fillCircleSingleColorClipped(color, cy, radius, cx);
    }
}

// client!ha.a (IIIII)V
void TextureOpShapeEllipse::fillCircleSingleColorClipped(jint color, jint cy, jint radius, jint cx) {
    jint x = 0;
    jint y = radius;
    jint err = -radius;
    jint step = -1;
    jint clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, radius + cx, TextureOpShapeRasterizer::clipLeft);
    jint clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - radius, TextureOpShapeRasterizer::clipLeft);
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], clampedLeft, clampedRight, color);
    while (x < y) {
        step += 2;
        err += step;
        jint yTop = 0;
        jint yBottom = 0;
        jint right = 0;
        jint left = 0;
        if (err > 0) {
            y--;
            yTop = cy - y;
            err -= y << 1;
            yBottom = cy + y;
            if (yBottom >= TextureOpShapeRasterizer::clipTop && yTop <= TextureOpShapeRasterizer::clipBottom) {
                right = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + x, TextureOpShapeRasterizer::clipLeft);
                left = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - x, TextureOpShapeRasterizer::clipLeft);
                if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                    ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], left, right, color);
                }
                if (TextureOpShapeRasterizer::clipTop <= yTop) {
                    ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], left, right, color);
                }
            }
        }
        x++;
        yTop = cy - x;
        yBottom = x + cy;
        if (yBottom >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= yTop) {
            right = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + y, TextureOpShapeRasterizer::clipLeft);
            left = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - y, TextureOpShapeRasterizer::clipLeft);
            if (yBottom <= TextureOpShapeRasterizer::clipBottom) {
                ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], left, right, color);
            }
            if (yTop >= TextureOpShapeRasterizer::clipTop) {
                ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], left, right, color);
            }
        }
    }
}

// client!fl.a (IIIIII)V
void TextureOpShapeEllipse::fillEllipseSingleColorFast(jint cy, jint cx, jint rx, jint ry, jint color) {
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], cx - rx, rx + cx, color);
    jint x = 0;
    jint rxSq = rx * rx;
    jint rySq = ry * ry;
    jint y = ry;
    jint rySq2 = rySq << 1;
    jint rxSq2 = rxSq << 1;
    jint ry2 = ry << 1;
    jint err1 = rySq2 + (1 - ry2) * rxSq;
    jint err2 = rySq - rxSq2 * (ry2 - 1);
    jint rxSq4 = rxSq << 2;
    jint rySq4 = rySq << 2;
    jint inc1 = rySq2 * 3;
    jint dec1 = rxSq2 * ((ry << 1) - 3);
    jint inc2 = rySq4;
    jint dec2 = rxSq4 * (ry - 1);
    while (y > 0) {
        y--;
        jint yBottom = y + cy;
        jint yTop = cy - y;
        if (err1 < 0) {
            while (err1 < 0) {
                x++;
                err1 += inc1;
                err2 += inc2;
                inc2 += rySq4;
                inc1 += rySq4;
            }
        }
        if (err2 < 0) {
            err1 += inc1;
            inc1 += rySq4;
            err2 += inc2;
            x++;
            inc2 += rySq4;
        }
        jint right = x + cx;
        err2 += -dec1;
        dec1 -= rxSq4;
        err1 += -dec2;
        jint left = cx - x;
        dec2 -= rxSq4;
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], left, right, color);
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], left, right, color);
    }
}

// client!cl.a (IIIBII)V
void TextureOpShapeEllipse::fillEllipseSingleColorClipped(jint color, jint ry, jint rx, jint cx, jint cy) {
    jint rxSq = rx * rx;
    jint x = 0;
    jint y = ry;
    jint rxSq2 = rxSq << 1;
    jint rySq = ry * ry;
    jint ry2 = ry << 1;
    jint rySq2 = rySq << 1;
    jint err1 = rxSq * (1 - ry2) + rySq2;
    jint err2 = rySq - rxSq2 * (ry2 - 1);
    jint rySq4 = rySq << 2;
    jint inc1 = rySq2 * 3;
    jint rxSq4 = rxSq << 2;
    jint dec1 = ((ry << 1) - 3) * rxSq2;
    jint inc2 = rySq4;
    jint yTop = 0;
    jint yBottom = 0;
    if (cy >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy) {
        yTop = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, rx + cx, TextureOpShapeRasterizer::clipLeft);
        yBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - rx, TextureOpShapeRasterizer::clipLeft);
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], yBottom, yTop, color);
    }
    jint dec2 = rxSq4 * (ry - 1);
    while (y > 0) {
        y--;
        if (err1 < 0) {
            while (err1 < 0) {
                x++;
                err1 += inc1;
                err2 += inc2;
                inc2 += rySq4;
                inc1 += rySq4;
            }
        }
        yTop = cy - y;
        if (err2 < 0) {
            err2 += inc2;
            err1 += inc1;
            inc1 += rySq4;
            inc2 += rySq4;
            x++;
        }
        err2 += -dec1;
        dec1 -= rxSq4;
        err1 += -dec2;
        yBottom = y + cy;
        if (TextureOpShapeRasterizer::clipTop <= yBottom && TextureOpShapeRasterizer::clipBottom >= yTop) {
            jint right = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, x + cx, TextureOpShapeRasterizer::clipLeft);
            jint left = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - x, TextureOpShapeRasterizer::clipLeft);
            if (yTop >= TextureOpShapeRasterizer::clipTop) {
                ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], left, right, color);
            }
            if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], left, right, color);
            }
        }
        dec2 -= rxSq4;
    }
}

// client!kc.c (III)V
void TextureOpShapeEllipse::renderFilledShape(jint w, jint h) {
    jint cx = (this->centerX * w) >> 12;
    jint rx = (w * this->radiusX) >> 12;
    jint cy = (this->centerY * h) >> 12;
    jint ry = (this->radiusY * h) >> 12;
    TextureOpShapeEllipse::fillEllipseSingleColor(this->fillColor, ry, cx, cy, rx);
}

// client!kc.a (IZI)V
void TextureOpShapeEllipse::renderOutlinedShape(jint h, jint w) {
}

// client!kc.a (III)V
void TextureOpShapeEllipse::renderBorderedShape(jint h, jint w) {
    jint cx = (w * this->centerX) >> 12;
    jint ry = (this->radiusY * h) >> 12;
    jint cy = (this->centerY * h) >> 12;
    jint rx = (this->radiusX * w) >> 12;
    TextureOpShapeEllipse::drawEllipseBordered(this->lineWidth, cx, cy, ry, this->outlineColor, this->fillColor, rx);
}


} // namespace rt4
