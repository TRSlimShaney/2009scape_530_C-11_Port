// rt4/TextureOpShapeRasterizer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpShapeRasterizer ----------------------------------------------

jint TextureOpShapeRasterizer::clipRight = 100;
jint TextureOpShapeRasterizer::clipBottom = 100;
jint TextureOpShapeRasterizer::clipLeft = 0;
jint TextureOpShapeRasterizer::clipTop = 0;

// client!si.<init> ()V
TextureOpShapeRasterizer::TextureOpShapeRasterizer() : TextureOp(0, true) {
}

TextureOpShapeRasterizer::~TextureOpShapeRasterizer() {
}

// client!id.a (IIBII)V
void TextureOpShapeRasterizer::setClipBounds(jint bottom, jint right) {
    TextureOpShapeRasterizer::clipRight = right;
    TextureOpShapeRasterizer::clipLeft = 0;
    TextureOpShapeRasterizer::clipTop = 0;
    TextureOpShapeRasterizer::clipBottom = bottom;
}

// client!ed.a (ZIIII)V
void TextureOpShapeRasterizer::drawVerticalLineClamped(jint y1, jint y2, jint color, jint x) {
    if (x >= TextureOpShapeRasterizer::clipLeft && x <= TextureOpShapeRasterizer::clipRight) {
        jint clampedY2 = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, y2, TextureOpShapeRasterizer::clipTop);
        jint clampedY1 = IntUtils::clamp(TextureOpShapeRasterizer::clipBottom, y1, TextureOpShapeRasterizer::clipTop);
        TextureOpShapeLine::fillVerticalLine(clampedY2, x, clampedY1, color);
    }
}

// client!ta.a (IIZII)V
void TextureOpShapeRasterizer::drawHorizontalLineClamped(jint x1, jint color, jint x2, jint y) {
    if (y >= TextureOpShapeRasterizer::clipTop && y <= TextureOpShapeRasterizer::clipBottom) {
        jint clampedX1 = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, x1, TextureOpShapeRasterizer::clipLeft);
        jint clampedX2 = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, x2, TextureOpShapeRasterizer::clipLeft);
        TextureOpShapeLine::fillRange(color, y, clampedX2, clampedX1);
    }
}

// client!sk.a (IIIIII)V
void TextureOpShapeRasterizer::drawLine(jint color, jint y2, jint x1, jint y1, jint x2) {
    jint dx = x2 - x1;
    jint dy = y2 - y1;
    if (dx == 0) {
        if (dy != 0) {
            TextureOpShapeRasterizer::drawVerticalLineClamped(y2, y1, color, x1);
        }
    } else if (dy == 0) {
        TextureOpShapeRasterizer::drawHorizontalLineClamped(x1, color, x2, y1);
    } else {
        jint slope = jvm::idiv((dy << 12), dx);
        jint yIntercept = y1 - ((slope * x1) >> 12);
        jint clippedX1 = 0;
        jint clippedY1 = 0;
        if (TextureOpShapeRasterizer::clipLeft > x1) {
            clippedX1 = TextureOpShapeRasterizer::clipLeft;
            clippedY1 = ((TextureOpShapeRasterizer::clipLeft * slope) >> 12) + yIntercept;
        } else if (x1 > TextureOpShapeRasterizer::clipRight) {
            clippedY1 = ((TextureOpShapeRasterizer::clipRight * slope) >> 12) + yIntercept;
            clippedX1 = TextureOpShapeRasterizer::clipRight;
        } else {
            clippedX1 = x1;
            clippedY1 = y1;
        }
        jint clippedX2 = 0;
        jint clippedY2 = 0;
        if (x2 < TextureOpShapeRasterizer::clipLeft) {
            clippedX2 = TextureOpShapeRasterizer::clipLeft;
            clippedY2 = yIntercept + ((slope * TextureOpShapeRasterizer::clipLeft) >> 12);
        } else if (TextureOpShapeRasterizer::clipRight < x2) {
            clippedX2 = TextureOpShapeRasterizer::clipRight;
            clippedY2 = yIntercept + ((slope * TextureOpShapeRasterizer::clipRight) >> 12);
        } else {
            clippedY2 = y2;
            clippedX2 = x2;
        }
        if (TextureOpShapeRasterizer::clipTop > clippedY2) {
            clippedX2 = jvm::idiv(((TextureOpShapeRasterizer::clipTop - yIntercept) << 12), slope);
            clippedY2 = TextureOpShapeRasterizer::clipTop;
        } else if (clippedY2 > TextureOpShapeRasterizer::clipBottom) {
            clippedY2 = TextureOpShapeRasterizer::clipBottom;
            clippedX2 = jvm::idiv(((TextureOpShapeRasterizer::clipBottom - yIntercept) << 12), slope);
        }
        if (clippedY1 < TextureOpShapeRasterizer::clipTop) {
            clippedY1 = TextureOpShapeRasterizer::clipTop;
            clippedX1 = jvm::idiv(((TextureOpShapeRasterizer::clipTop - yIntercept) << 12), slope);
        } else if (TextureOpShapeRasterizer::clipBottom < clippedY1) {
            clippedY1 = TextureOpShapeRasterizer::clipBottom;
            clippedX1 = jvm::idiv(((TextureOpShapeRasterizer::clipBottom - yIntercept) << 12), slope);
        }
        TextureOpShapeLine::plotLine(color, clippedY2, clippedY1, clippedX2, clippedX1);
    }
}

// client!sk.a (IIIIBIII)V
void TextureOpShapeRasterizer::drawEllipseBorderedClipped(jint outerRadiusX, jint fillColor, jint borderColor, jint borderWidth, jint cy, jint cx, jint radiusY) {
    jint outerX = 0;
    jint innerRadiusX = outerRadiusX - borderWidth;
    jint innerX = 0;
    jint y = radiusY;
    jint rySq = radiusY * radiusY;
    jint innerRadiusY = radiusY - borderWidth;
    jint outerRxSq = outerRadiusX * outerRadiusX;
    jint rySq2 = rySq << 1;
    jint innerRySq = innerRadiusY * innerRadiusY;
    jint innerRxSq = innerRadiusX * innerRadiusX;
    jint outerRxSq2 = outerRxSq << 1;
    jint innerRySq2 = innerRySq << 1;
    jint innerRxSq2 = innerRxSq << 1;
    jint innerRy2 = innerRadiusY << 1;
    jint ry2 = radiusY << 1;
    jint outerErr1 = rySq2 + outerRxSq * (1 - ry2);
    jint outerErr2 = rySq - (ry2 - 1) * outerRxSq2;
    jint innerErr1 = innerRySq2 + innerRxSq * (1 - innerRy2);
    jint innerErr2 = innerRySq - innerRxSq2 * (innerRy2 - 1);
    jint rySq4 = rySq << 2;
    jint outerRxSq4 = outerRxSq << 2;
    jint innerRySq4 = innerRySq << 2;
    jint outerInc1 = rySq2 * 3;
    jint outerDec1 = (ry2 - 3) * outerRxSq2;
    jint innerRxSq4 = innerRxSq << 2;
    jint innerInc1 = innerRySq2 * 3;
    jint innerDec1 = (innerRy2 - 3) * innerRxSq2;
    jint outerDec2 = (radiusY - 1) * outerRxSq4;
    jint innerInc2 = innerRySq4;
    jint outerInc2 = rySq4;
    jint innerDec2 = (innerRadiusY - 1) * innerRxSq4;
    jint yTop = 0;
    jint yBottom = 0;
    jint xRight = 0;
    jint xLeft = 0;
    if (cy >= TextureOpShapeRasterizer::clipTop && TextureOpShapeRasterizer::clipBottom >= cy) {
        jvm::JArray<jint> row = TextureOpShapeLine::canvas[cy];
        yTop = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - outerRadiusX, TextureOpShapeRasterizer::clipLeft);
        yBottom = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + outerRadiusX, TextureOpShapeRasterizer::clipLeft);
        xRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - innerRadiusX, TextureOpShapeRasterizer::clipLeft);
        xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + innerRadiusX, TextureOpShapeRasterizer::clipLeft);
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
        jboolean hasInner = y <= innerRadiusY;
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
        if (TextureOpShapeRasterizer::clipTop <= yBottom && TextureOpShapeRasterizer::clipBottom >= yTop) {
            xRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + outerX, TextureOpShapeRasterizer::clipLeft);
            xLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - outerX, TextureOpShapeRasterizer::clipLeft);
            if (hasInner) {
                jint innerRight = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx + innerX, TextureOpShapeRasterizer::clipLeft);
                jint innerLeft = IntUtils::clamp(TextureOpShapeRasterizer::clipRight, cx - innerX, TextureOpShapeRasterizer::clipLeft);
                jvm::JArray<jint> scanline;
                if (TextureOpShapeRasterizer::clipTop <= yTop) {
                    scanline = TextureOpShapeLine::canvas[yTop];
                    ArrayUtils::fillRange(scanline, xLeft, innerLeft, borderColor);
                    ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                    ArrayUtils::fillRange(scanline, innerRight, xRight, borderColor);
                }
                if (yBottom <= TextureOpShapeRasterizer::clipBottom) {
                    scanline = TextureOpShapeLine::canvas[yBottom];
                    ArrayUtils::fillRange(scanline, xLeft, innerLeft, borderColor);
                    ArrayUtils::fillRange(scanline, innerLeft, innerRight, fillColor);
                    ArrayUtils::fillRange(scanline, innerRight, xRight, borderColor);
                }
            } else {
                if (TextureOpShapeRasterizer::clipTop <= yTop) {
                    ArrayUtils::fillRange(TextureOpShapeLine::canvas[yTop], xLeft, xRight, borderColor);
                }
                if (TextureOpShapeRasterizer::clipBottom >= yBottom) {
                    ArrayUtils::fillRange(TextureOpShapeLine::canvas[yBottom], xLeft, xRight, borderColor);
                }
            }
        }
    }
}

// client!si.a (IB)[I
jvm::JArray<jint> TextureOpShapeRasterizer::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        this->rasterizeShapes(this->monochromeImageCache->getAll());
    }
    return output;
}

// client!si.a (I[[I)V
void TextureOpShapeRasterizer::rasterizeShapes(jvm::JArray<jvm::JArray<jint> > canvas) {
    jint h = Texture::height;
    jint w = Texture::width;
    TextureOpShapeLine::setCanvas(canvas);
    TextureOpShapeRasterizer::setClipBounds(Texture::heightMask, Texture::widthMask);
    if (this->shapes == nullptr) {
        return;
    }
    for (jint i = 0; i < this->shapes.length(); i++) {
        jvm::Ref<TextureOpShape> shape = this->shapes[i];
        jint fill = shape->fillColor;
        jint outline = shape->outlineColor;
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

// client!si.a (ILclient!wa;Z)V
void TextureOpShapeRasterizer::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->shapes = jvm::JArray<jvm::Ref<TextureOpShape> >(buf->g1());
        for (jint i = 0; i < this->shapes.length(); i++) {
            jint type = buf->g1();
            if (type == 0) {
                this->shapes[i] = TextureOpShapeRect::create(buf);
            } else if (type == 1) {
                this->shapes[i] = TextureOpShapeBezier::create(buf);
            } else if (type == 2) {
                this->shapes[i] = TextureOpShapeLine::create(buf);
            } else if (type == 3) {
                this->shapes[i] = TextureOpShapeEllipse::create(buf);
            }
        }
    } else if (opcode == 1) {
        this->monochrome = buf->g1() == 1;
    }
}

// client!si.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpShapeRasterizer::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jint w = Texture::width;
        jint h = Texture::height;
        jvm::JArray<jvm::JArray<jint> > packedCanvas = jvm::newArray2D<jint>(h, w);
        jvm::JArray<jvm::JArray<jvm::JArray<jint> > > colorCache = this->colorImageCache->get();
        this->rasterizeShapes(packedCanvas);
        for (jint y = 0; y < Texture::height; y++) {
            jvm::JArray<jint> packed = packedCanvas[y];
            jvm::JArray<jvm::JArray<jint> > channels = colorCache[y];
            jvm::JArray<jint> destR = channels[0];
            jvm::JArray<jint> destG = channels[1];
            jvm::JArray<jint> destB = channels[2];
            for (jint x = 0; x < Texture::width; x++) {
                jint color = packed[x];
                destB[x] = (color & 0xFF) << 4;
                destG[x] = (color >> 4) & 0xFF0;
                destR[x] = (color >> 12) & 0xFF0;
            }
        }
    }
    return output;
}


} // namespace rt4
