#include "rt4/TextureOpShapeRasterizer.h"

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/IntUtils.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/TextureOpShape.h"
#include "rt4/TextureOpShapeBezier.h"
#include "rt4/TextureOpShapeEllipse.h"
#include "rt4/TextureOpShapeLine.h"
#include "rt4/TextureOpShapeRect.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int TextureOpShapeRasterizer::clipRight = 100;
int TextureOpShapeRasterizer::clipBottom = 100;
int TextureOpShapeRasterizer::clipLeft = 0;
int TextureOpShapeRasterizer::clipTop = 0;

TextureOpShapeRasterizer::TextureOpShapeRasterizer() : TextureOp(0, true) {
}

TextureOpShapeRasterizer::~TextureOpShapeRasterizer() {
}

void TextureOpShapeRasterizer::setClipBounds(int bottom, int right) {
    clipRight = right;
    clipLeft = 0;
    clipTop = 0;
    clipBottom = bottom;
}

void TextureOpShapeRasterizer::drawVerticalLineClamped(int y1, int y2, int color, int x) {
    if (x >= clipLeft && x <= clipRight) {
        int clampedY2 = IntUtils::clamp(clipBottom, y2, clipTop);
        int clampedY1 = IntUtils::clamp(clipBottom, y1, clipTop);
        TextureOpShapeLine::fillVerticalLine(clampedY2, x, clampedY1, color);
    }
}

void TextureOpShapeRasterizer::drawHorizontalLineClamped(int x1, int color, int x2, int y) {
    if (y >= clipTop && y <= clipBottom) {
        int clampedX1 = IntUtils::clamp(clipRight, x1, clipLeft);
        int clampedX2 = IntUtils::clamp(clipRight, x2, clipLeft);
        TextureOpShapeLine::fillRange(color, y, clampedX2, clampedX1);
    }
}

void TextureOpShapeRasterizer::drawLine(int color, int y2, int x1, int y1, int x2) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    if (dx == 0) {
        if (dy != 0) {
            drawVerticalLineClamped(y2, y1, color, x1);
        }
    } else if (dy == 0) {
        drawHorizontalLineClamped(x1, color, x2, y1);
    } else {
        int slope = jvm::idiv((dy << 12), dx);
        int yIntercept = y1 - ((slope * x1) >> 12);
        int clippedX1 = 0;
        int clippedY1 = 0;
        if (clipLeft > x1) {
            clippedX1 = clipLeft;
            clippedY1 = ((clipLeft * slope) >> 12) + yIntercept;
        } else if (x1 > clipRight) {
            clippedY1 = ((clipRight * slope) >> 12) + yIntercept;
            clippedX1 = clipRight;
        } else {
            clippedX1 = x1;
            clippedY1 = y1;
        }
        int clippedX2 = 0;
        int clippedY2 = 0;
        if (x2 < clipLeft) {
            clippedX2 = clipLeft;
            clippedY2 = yIntercept + ((slope * clipLeft) >> 12);
        } else if (clipRight < x2) {
            clippedX2 = clipRight;
            clippedY2 = yIntercept + ((slope * clipRight) >> 12);
        } else {
            clippedY2 = y2;
            clippedX2 = x2;
        }
        if (clipTop > clippedY2) {
            clippedX2 = jvm::idiv(((clipTop - yIntercept) << 12), slope);
            clippedY2 = clipTop;
        } else if (clippedY2 > clipBottom) {
            clippedY2 = clipBottom;
            clippedX2 = jvm::idiv(((clipBottom - yIntercept) << 12), slope);
        }
        if (clippedY1 < clipTop) {
            clippedY1 = clipTop;
            clippedX1 = jvm::idiv(((clipTop - yIntercept) << 12), slope);
        } else if (clipBottom < clippedY1) {
            clippedY1 = clipBottom;
            clippedX1 = jvm::idiv(((clipBottom - yIntercept) << 12), slope);
        }
        TextureOpShapeLine::plotLine(color, clippedY2, clippedY1, clippedX2, clippedX1);
    }
}

void TextureOpShapeRasterizer::drawEllipseBorderedClipped(int outerRadiusX, int fillColor, int borderColor, int borderWidth, int cy, int cx, int radiusY) {
    int outerX = 0;
    int innerRadiusX = outerRadiusX - borderWidth;
    int innerX = 0;
    int y = radiusY;
    int rySq = radiusY * radiusY;
    int innerRadiusY = radiusY - borderWidth;
    int outerRxSq = outerRadiusX * outerRadiusX;
    int rySq2 = rySq << 1;
    int innerRySq = innerRadiusY * innerRadiusY;
    int innerRxSq = innerRadiusX * innerRadiusX;
    int outerRxSq2 = outerRxSq << 1;
    int innerRySq2 = innerRySq << 1;
    int innerRxSq2 = innerRxSq << 1;
    int innerRy2 = innerRadiusY << 1;
    int ry2 = radiusY << 1;
    int outerErr1 = rySq2 + outerRxSq * (1 - ry2);
    int outerErr2 = rySq - (ry2 - 1) * outerRxSq2;
    int innerErr1 = innerRySq2 + innerRxSq * (1 - innerRy2);
    int innerErr2 = innerRySq - innerRxSq2 * (innerRy2 - 1);
    int rySq4 = rySq << 2;
    int outerRxSq4 = outerRxSq << 2;
    int innerRySq4 = innerRySq << 2;
    int outerInc1 = rySq2 * 3;
    int outerDec1 = (ry2 - 3) * outerRxSq2;
    int innerRxSq4 = innerRxSq << 2;
    int innerInc1 = innerRySq2 * 3;
    int innerDec1 = (innerRy2 - 3) * innerRxSq2;
    int outerDec2 = (radiusY - 1) * outerRxSq4;
    int innerInc2 = innerRySq4;
    int outerInc2 = rySq4;
    int innerDec2 = (innerRadiusY - 1) * innerRxSq4;
    int yTop = 0;
    int yBottom = 0;
    int xRight = 0;
    int xLeft = 0;
    if (cy >= clipTop && TextureOpShapeRasterizer::clipBottom >= cy) {
        jvm::JArray<int> row = TextureOpShapeLine::canvas[cy];
        yTop = IntUtils::clamp(clipRight, cx - outerRadiusX, clipLeft);
        yBottom = IntUtils::clamp(clipRight, cx + outerRadiusX, clipLeft);
        xRight = IntUtils::clamp(clipRight, cx - innerRadiusX, clipLeft);
        xLeft = IntUtils::clamp(clipRight, cx + innerRadiusX, clipLeft);
        ArrayUtils::fillRange(row, yTop, xRight, borderColor);
        ArrayUtils::fillRange(row, xRight, xLeft, fillColor);
        ArrayUtils::fillRange(row, xLeft, yBottom, borderColor);
    }
    while (y > 0) {
        if (outerErr1 < 0) {
            while (outerErr1 < 0) {
                outerErr1 += outerInc1;
                outerInc1 += rySq4;
                outerX++;
                outerErr2 += outerInc2;
                outerInc2 += rySq4;
            }
        }
        bool hasInner = y <= innerRadiusY;
        if (outerErr2 < 0) {
            outerErr2 += outerInc2;
            outerErr1 += outerInc1;
            outerX++;
            outerInc2 += rySq4;
            outerInc1 += rySq4;
        }
        if (hasInner) {
            if (innerErr1 < 0) {
                while (innerErr1 < 0) {
                    innerX++;
                    innerErr2 += innerInc2;
                    innerInc2 += innerRySq4;
                    innerErr1 += innerInc1;
                    innerInc1 += innerRySq4;
                }
            }
            if (innerErr2 < 0) {
                innerX++;
                innerErr2 += innerInc2;
                innerErr1 += innerInc1;
                innerInc2 += innerRySq4;
                innerInc1 += innerRySq4;
            }
            innerErr1 += -innerDec2;
            innerDec2 -= innerRxSq4;
            innerErr2 += -innerDec1;
            innerDec1 -= innerRxSq4;
        }
        outerErr2 += -outerDec1;
        outerErr1 += -outerDec2;
        outerDec2 -= outerRxSq4;
        outerDec1 -= outerRxSq4;
        y--;
        yBottom = cy + y;
        yTop = cy - y;
        if (clipTop <= yBottom && TextureOpShapeRasterizer::clipBottom >= yTop) {
            xRight = IntUtils::clamp(clipRight, cx + outerX, clipLeft);
            xLeft = IntUtils::clamp(clipRight, cx - outerX, clipLeft);
            if (hasInner) {
                int innerRight = IntUtils::clamp(clipRight, cx + innerX, clipLeft);
                int innerLeft = IntUtils::clamp(clipRight, cx - innerX, clipLeft);
                jvm::JArray<int> scanline;
                if (clipTop <= yTop) {
                    scanline = TextureOpShapeLine::canvas[yTop];
                    ArrayUtils::fillRange(scanline, xLeft, innerLeft, borderColor);
                    ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                    ArrayUtils::fillRange(scanline, innerRight, xRight, borderColor);
                }
                if (yBottom <= clipBottom) {
                    scanline = TextureOpShapeLine::canvas[yBottom];
                    ArrayUtils::fillRange(scanline, xLeft, innerLeft, borderColor);
                    ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                    ArrayUtils::fillRange(scanline, innerRight, xRight, borderColor);
                }
            } else {
                if (clipTop <= yTop) {
                    ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], xLeft, xRight, borderColor);
                }
                if (clipBottom >= yBottom) {
                    ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], xLeft, xRight, borderColor);
                }
            }
        }
    }
}

jvm::JArray<int> TextureOpShapeRasterizer::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        rasterizeShapes(monochromeImageCache->getAll());
    }
    return output;
}

void TextureOpShapeRasterizer::rasterizeShapes(jvm::JArray<jvm::JArray<int> > canvas) {
    int h = Texture::height;
    int w = Texture::width;
    TextureOpShapeLine::setCanvas(canvas);
    setClipBounds(Texture::heightMask, Texture::widthMask);
    if (shapes == nullptr) {
        return;
    }
    for (int i = 0; i < shapes.length(); i++) {
        jvm::Ref<TextureOpShape> shape = shapes[i];
        int fill = shape->fillColor;
        int outline = shape->outlineColor;
        if (fill >= 0) {
            if (outline < 0) {
                shape->renderFilledShape(w, h);
            } else {
                shape->renderBorderedShape(h, w);
            }
        } else if (outline >= 0) {
            shape->renderOutlinedShape(h, w);
        }
    }
}

void TextureOpShapeRasterizer::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        shapes = jvm::JArray<jvm::Ref<TextureOpShape> >(buf->g1());
        for (int i = 0; i < shapes.length(); i++) {
            int type = buf->g1();
            if (type == 0) {
                shapes[i] = TextureOpShapeRect::create(buf);
            } else if (type == 1) {
                shapes[i] = TextureOpShapeBezier::create(buf);
            } else if (type == 2) {
                shapes[i] = TextureOpShapeLine::create(buf);
            } else if (type == 3) {
                shapes[i] = TextureOpShapeEllipse::create(buf);
            }
        }
    } else if (opcode == 1) {
        monochrome = buf->g1() == 1;
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpShapeRasterizer::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        int w = Texture::width;
        int h = Texture::height;
        jvm::JArray<jvm::JArray<int> > packedCanvas = jvm::newArray2D<int>(h, w);
        jvm::JArray<jvm::JArray<jvm::JArray<int> > > colorCache = colorImageCache->get();
        rasterizeShapes(packedCanvas);
        for (int y = 0; y < Texture::height; y++) {
            jvm::JArray<int> packed = packedCanvas[y];
            jvm::JArray<jvm::JArray<int> > channels = colorCache[y];
            jvm::JArray<int> destR = channels[0];
            jvm::JArray<int> destG = channels[1];
            jvm::JArray<int> destB = channels[2];
            for (int x = 0; x < Texture::width; x++) {
                int color = packed[x];
                destB[x] = (color & 0xFF) << 4;
                destG[x] = (color >> 4) & 0xFF0;
                destR[x] = (color >> 12) & 0xFF0;
            }
        }
    }
    return output;
}

} // namespace rt4
