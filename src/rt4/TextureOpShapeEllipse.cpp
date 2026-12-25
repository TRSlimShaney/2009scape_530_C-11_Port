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

jvm::JArray<int> TextureOpShapeEllipse::scratchBuffer;

TextureOpShapeEllipse::TextureOpShapeEllipse(int centerX, int centerY, int radiusX, int radiusY, int fillColor, int outlineColor, int lineWidth) : TextureOpShape(fillColor, outlineColor, lineWidth) {
    this->radiusY = radiusY;
    this->centerX = centerX;
    this->centerY = centerY;
    this->radiusX = radiusX;
}

TextureOpShapeEllipse::~TextureOpShapeEllipse() {
}

jvm::Ref<TextureOpShapeEllipse> TextureOpShapeEllipse::create(jvm::Ref<Buffer> buf) {
    return [&]() -> jvm::Ref<TextureOpShapeEllipse> { int seq1 = buf->g2b(); int seq2 = buf->g2b(); int seq3 = buf->g2b(); int seq4 = buf->g2b(); int seq5 = buf->g3(); int seq6 = buf->g3(); return jvm::jnew<TextureOpShapeEllipse>(seq1, seq2, seq3, seq4, seq5, seq6, buf->g1()); }();
}

void TextureOpShapeEllipse::drawEllipseBordered(int borderWidth, int cx, int cy, int ry, int borderColor, int fillColor, int rx) {
    if (ry == rx) {
        drawCircleBordered(borderWidth, cy, fillColor, rx, cx, borderColor);
    } else if (cx - rx >= TextureOpShapeRasterizer::clipLeft && rx + cx <= TextureOpShapeRasterizer::clipRight && TextureOpShapeRasterizer::clipTop <= cy - ry && TextureOpShapeRasterizer::clipBottom >= cy + ry) {
        drawEllipseBorderedFast(fillColor, cx, cy, borderColor, rx, ry, borderWidth);
    } else {
        TextureOpShapeRasterizer::drawEllipseBorderedClipped(rx, fillColor, borderColor, borderWidth, cy, cx, ry);
    }
}

void TextureOpShapeEllipse::drawEllipseBorderedFast(int fillColor, int cx, int cy, int borderColor, int rx, int ry, int borderWidth) {
    int outerX = 0;
    int y = ry;
    int innerX = 0;
    int innerRx = rx - borderWidth;
    int rxSq = rx * rx;
    int innerRy = ry - borderWidth;
    int rySq = ry * ry;
    int innerRySq = innerRy * innerRy;
    int rySq2 = rySq << 1;
    int rxSq2 = rxSq << 1;
    int innerRySq2 = innerRySq << 1;
    int innerRxSq = innerRx * innerRx;
    int innerRxSq2 = innerRxSq << 1;
    int ry2 = ry << 1;
    int innerRy2 = innerRy << 1;
    int outerErr2 = rySq - (ry2 - 1) * rxSq2;
    int innerErr1 = innerRxSq * (1 - innerRy2) + innerRySq2;
    int outerErr1 = (1 - ry2) * rxSq + rySq2;
    int rxSq4 = rxSq << 2;
    int innerErr2 = innerRySq - innerRxSq2 * (innerRy2 - 1);
    int innerRxSq4 = innerRxSq << 2;
    int rySq4 = rySq << 2;
    int innerRySq4 = innerRySq << 2;
    int outerDec1 = (ry2 - 3) * rxSq2;
    int outerInc1 = rySq2 * 3;
    int innerDec1 = (innerRy2 - 3) * innerRxSq2;
    int innerInc1 = innerRySq2 * 3;
    int outerInc2 = rySq4;
    int innerInc2 = innerRySq4;
    int innerDec2 = (innerRy - 1) * innerRxSq4;
    int outerDec2 = (ry - 1) * rxSq4;
    jvm::JArray<int> centerRow = TextureOpShapeLine::canvas[cy];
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
        bool hasInner = y <= innerRy;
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
        int yTop = cy - y;
        int xRight = outerX + cx;
        outerDec2 -= rxSq4;
        int yBottom = y + cy;
        int xLeft = cx - outerX;
        if (hasInner) {
            int innerRight = cx + innerX;
            int innerLeft = cx - innerX;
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

void TextureOpShapeEllipse::drawCircleBordered(int borderWidth, int cy, int fillColor, int radius, int cx, int borderColor) {
    if (cx - radius >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= cx + radius && TextureOpShapeRasterizer::clipTop <= cy - radius && TextureOpShapeRasterizer::clipBottom >= radius + cy) {
        drawCircleBorderedFast(borderColor, borderWidth, cy, fillColor, radius, cx);
    } else {
        drawCircleBorderedClipped(fillColor, cy, radius, borderColor, borderWidth, cx);
    }
}

void TextureOpShapeEllipse::drawCircleBorderedFast(int borderColor, int borderWidth, int cy, int fillColor, int radius, int cx) {
    ensureScratchBufferCapacity(radius);
    int innerRadius = radius - borderWidth;
    int x = 0;
    if (innerRadius < 0) {
        innerRadius = 0;
    }
    int outerErr = -radius;
    int outerY = radius;
    int innerY = innerRadius;
    int innerErr = -innerRadius;
    int innerStep = -1;
    jvm::JArray<int> centerRow = TextureOpShapeLine::canvas[cy];
    int rightInnerEdge = cx + innerRadius;
    int outerStep = -1;
    int leftInnerEdge = cx - innerRadius;
    ArrayUtils::fillRange(centerRow, cx - radius, leftInnerEdge, borderColor);
    ArrayUtils::fillRange(centerRow, leftInnerEdge, rightInnerEdge, fillColor);
    ArrayUtils::fillRange(centerRow, rightInnerEdge, cx + radius, borderColor);
    while (x < outerY) {
        innerStep += 2;
        innerErr += innerStep;
        if (innerErr >= 0 && innerY >= 1) {
            scratchBuffer[innerY] = x;
            innerY--;
            innerErr -= innerY << 1;
        }
        x++;
        outerStep += 2;
        outerErr += outerStep;
        jvm::JArray<int> rowA;
        jvm::JArray<int> rowB;
        int innerXAtY = 0;
        int outerRight = 0;
        int outerLeft = 0;
        int innerRight = 0;
        int innerLeft = 0;
        if (outerErr >= 0) {
            outerY--;
            outerErr -= outerY << 1;
            if (innerRadius > outerY) {
                rowA = TextureOpShapeLine::canvas[outerY + cy];
                rowB = TextureOpShapeLine::canvas[cy - outerY];
                outerLeft = cx - x;
                outerRight = x + cx;
                innerXAtY = scratchBuffer[outerY];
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
            outerLeft = x <= innerY ? innerY : scratchBuffer[x];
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

void TextureOpShapeEllipse::drawCircleBorderedClipped(int fillColor, int cy, int radius, int borderColor, int borderWidth, int cx) {
    int innerRadius = radius - borderWidth;
    ensureScratchBufferCapacity(radius);
    int x = 0;
    if (innerRadius < 0) {
        innerRadius = 0;
    }
    int outerY = radius;
    int outerErr = -radius;
    int innerErr = -innerRadius;
    int innerY = innerRadius;
    int outerStep = -1;
    int yBottom = 0;
    int xRight = 0;
    int xLeft = 0;
    int xInner = 0;
    if (cy >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy) {
        jvm::JArray<int> centerRow = TextureOpShapeLine::canvas[cy];
        yBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - radius, TextureOpShapeRasterizer::clipLeft);
        xRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, radius + cx, TextureOpShapeRasterizer::clipLeft);
        xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - innerRadius, TextureOpShapeRasterizer::clipLeft);
        xInner = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + innerRadius, TextureOpShapeRasterizer::clipLeft);
        ArrayUtils::fillRange(centerRow, yBottom, xLeft, borderColor);
        ArrayUtils::fillRange(centerRow, xLeft, xInner, fillColor);
        ArrayUtils::fillRange(centerRow, xInner, xRight, borderColor);
    }
    int innerStep = -1;
    while (x < outerY) {
        outerStep += 2;
        innerStep += 2;
        innerErr += innerStep;
        outerErr += outerStep;
        if (innerErr >= 0 && innerY >= 1) {
            innerY--;
            scratchBuffer[innerY] = x;
            innerErr -= innerY << 1;
        }
        x++;
        int innerRight = 0;
        int innerLeft = 0;
        jvm::JArray<int> scanline;
        int yTop = 0;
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
                    xRight = scratchBuffer[outerY];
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
                    xInner = innerY >= x ? innerY : scratchBuffer[x];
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

void TextureOpShapeEllipse::ensureScratchBufferCapacity(int capacity) {
    if ((scratchBuffer == nullptr) || (scratchBuffer.length() < capacity)) {
        scratchBuffer = jvm::JArray<int>(capacity);
    }
}

void TextureOpShapeEllipse::fillEllipseSingleColor(int color, int ry, int cx, int cy, int rx) {
    if (ry == rx) {
        fillCircleSingleColor(rx, cx, color, cy);
    } else if (TextureOpShapeRasterizer::clipLeft <= cx - rx && cx + rx <= TextureOpShapeRasterizer::clipRight && cy - ry >= TextureOpShapeRasterizer::clipTop && cy + ry <= TextureOpShapeRasterizer::clipBottom) {
        fillEllipseSingleColorFast(cy, cx, rx, ry, color);
    } else {
        fillEllipseSingleColorClipped(color, ry, rx, cx, cy);
    }
}

void TextureOpShapeEllipse::fillCircleSingleColor(int radius, int cx, int color, int cy) {
    if (cx - radius >= TextureOpShapeRasterizer::clipLeft && TextureOpShapeRasterizer::clipRight >= radius + cx && cy - radius >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= radius + cy) {
        TextureOpShapeLine::fillCircle(cx, radius, color, cy);
    } else {
        fillCircleSingleColorClipped(color, cy, radius, cx);
    }
}

void TextureOpShapeEllipse::fillCircleSingleColorClipped(int color, int cy, int radius, int cx) {
    int x = 0;
    int y = radius;
    int err = -radius;
    int step = -1;
    int clampedRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, radius + cx, TextureOpShapeRasterizer::clipLeft);
    int clampedLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - radius, TextureOpShapeRasterizer::clipLeft);
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], clampedLeft, clampedRight, color);
    while (x < y) {
        step += 2;
        err += step;
        int yTop = 0;
        int yBottom = 0;
        int right = 0;
        int left = 0;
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

void TextureOpShapeEllipse::fillEllipseSingleColorFast(int cy, int cx, int rx, int ry, int color) {
    ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], cx - rx, rx + cx, color);
    int x = 0;
    int rxSq = rx * rx;
    int rySq = ry * ry;
    int y = ry;
    int rySq2 = rySq << 1;
    int rxSq2 = rxSq << 1;
    int ry2 = ry << 1;
    int err1 = rySq2 + (1 - ry2) * rxSq;
    int err2 = rySq - rxSq2 * (ry2 - 1);
    int rxSq4 = rxSq << 2;
    int rySq4 = rySq << 2;
    int inc1 = rySq2 * 3;
    int dec1 = rxSq2 * ((ry << 1) - 3);
    int inc2 = rySq4;
    int dec2 = rxSq4 * (ry - 1);
    while (y > 0) {
        y--;
        int yBottom = y + cy;
        int yTop = cy - y;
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
        int right = x + cx;
        err2 += -dec1;
        dec1 -= rxSq4;
        err1 += -dec2;
        int left = cx - x;
        dec2 -= rxSq4;
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], left, right, color);
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], left, right, color);
    }
}

void TextureOpShapeEllipse::fillEllipseSingleColorClipped(int color, int ry, int rx, int cx, int cy) {
    int rxSq = rx * rx;
    int x = 0;
    int y = ry;
    int rxSq2 = rxSq << 1;
    int rySq = ry * ry;
    int ry2 = ry << 1;
    int rySq2 = rySq << 1;
    int err1 = rxSq * (1 - ry2) + rySq2;
    int err2 = rySq - rxSq2 * (ry2 - 1);
    int rySq4 = rySq << 2;
    int inc1 = rySq2 * 3;
    int rxSq4 = rxSq << 2;
    int dec1 = ((ry << 1) - 3) * rxSq2;
    int inc2 = rySq4;
    int yTop = 0;
    int yBottom = 0;
    if (cy >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy) {
        yTop = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, rx + cx, TextureOpShapeRasterizer::clipLeft);
        yBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - rx, TextureOpShapeRasterizer::clipLeft);
        ArrayUtils::fillRange(TextureOpShapeLine::canvas[cy], yBottom, yTop, color);
    }
    int dec2 = rxSq4 * (ry - 1);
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
            int right = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, x + cx, TextureOpShapeRasterizer::clipLeft);
            int left = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - x, TextureOpShapeRasterizer::clipLeft);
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

void TextureOpShapeEllipse::renderFilledShape(int w, int h) {
    int cx = (centerX * w) >> 12;
    int rx = (w * radiusX) >> 12;
    int cy = (centerY * h) >> 12;
    int ry = (radiusY * h) >> 12;
    fillEllipseSingleColor(fillColor, ry, cx, cy, rx);
}

void TextureOpShapeEllipse::renderOutlinedShape(int h, int w) {
}

void TextureOpShapeEllipse::renderBorderedShape(int h, int w) {
    int cx = (w * centerX) >> 12;
    int ry = (radiusY * h) >> 12;
    int cy = (centerY * h) >> 12;
    int rx = (radiusX * w) >> 12;
    drawEllipseBordered(lineWidth, cx, cy, ry, outlineColor, fillColor, rx);
}

} // namespace rt4
