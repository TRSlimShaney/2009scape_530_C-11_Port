// rt4/SoftwareRaster.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SoftwareRaster.h"

#include <cmath>

#include "rt4/FrameBuffer.h"
#include "rt4/Rasteriser.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftwareRaster --------------------------------------------------------

jint SoftwareRaster::width;
jint SoftwareRaster::height;
jvm::JArray<jint> SoftwareRaster::lineMaskStarts;
jvm::JArray<jint> SoftwareRaster::lineMaskWidths;
jvm::JArray<jint> SoftwareRaster::pixels;
jint SoftwareRaster::clipLeft = 0;
jint SoftwareRaster::clipTop = 0;
jint SoftwareRaster::clipRight = 0;
jint SoftwareRaster::clipBottom = 0;
jvm::Ref<FrameBuffer> SoftwareRaster::frameBuffer;

SoftwareRaster::SoftwareRaster() {
}

SoftwareRaster::~SoftwareRaster() {
}

// client!kb.a ()V
void SoftwareRaster::clearLineMasks() {
    SoftwareRaster::lineMaskStarts = nullptr;
    SoftwareRaster::lineMaskWidths = nullptr;
}

// client!kb.a (IIIII)V
void SoftwareRaster::drawRect(jint x, jint y, jint w, jint h, jint color) {
    SoftwareRaster::drawHorizontalLine(x, y, w, color);
    SoftwareRaster::drawHorizontalLine(x, y + h - 1, w, color);
    SoftwareRaster::drawVerticalLine(x, y, h, color);
    SoftwareRaster::drawVerticalLine(x + w - 1, y, h, color);
}

// client!kb.a (IIIIII)V
void SoftwareRaster::fillRectAlpha(jint x, jint y, jint w, jint h, jint color, jint alpha) {
    if (x < SoftwareRaster::clipLeft) {
        w -= SoftwareRaster::clipLeft - x;
        x = SoftwareRaster::clipLeft;
    }
    if (y < SoftwareRaster::clipTop) {
        h -= SoftwareRaster::clipTop - y;
        y = SoftwareRaster::clipTop;
    }
    if (x + w > SoftwareRaster::clipRight) {
        w = SoftwareRaster::clipRight - x;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h = SoftwareRaster::clipBottom - y;
    }
    jint srcColor = ((((color & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * alpha) >> 8) & 0xFF00);
    jint invAlpha = 256 - alpha;
    jint stride = SoftwareRaster::width - w;
    jint offset = x + y * SoftwareRaster::width;
    for (jint row = 0; row < h; row++) {
        for (jint col = -w; col < 0; col++) {
            jint dstColor = SoftwareRaster::pixels[offset];
            jint blendedDst = ((((dstColor & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((dstColor & 0xFF00) * invAlpha) >> 8) & 0xFF00);
            SoftwareRaster::pixels[offset++] = srcColor + blendedDst;
        }
        offset += stride;
    }
}

// client!kb.a (III)V
void SoftwareRaster::drawDot(jint x, jint y) {
    if (x >= SoftwareRaster::clipLeft && y >= SoftwareRaster::clipTop && x < SoftwareRaster::clipRight && y < SoftwareRaster::clipBottom) {
        SoftwareRaster::pixels[x + y * SoftwareRaster::width] = 16776960;
    }
}

// client!kb.a ([I[I)V
void SoftwareRaster::setLineMasks(jvm::JArray<jint> starts, jvm::JArray<jint> widths) {
    if ((starts.length() != SoftwareRaster::clipBottom - SoftwareRaster::clipTop) || (widths.length() != SoftwareRaster::clipBottom - SoftwareRaster::clipTop)) {
        throw jvm::IllegalArgumentException();
    }
    SoftwareRaster::lineMaskStarts = starts;
    SoftwareRaster::lineMaskWidths = widths;
}

// client!kb.b (IIIIII)V
void SoftwareRaster::drawRectAlpha(jint x, jint y, jint w, jint h, jint color, jint alpha) {
    SoftwareRaster::drawHorizontalLineAlpha(x, y, w, color, alpha);
    SoftwareRaster::drawHorizontalLineAlpha(x, y + h - 1, w, color, alpha);
    if (h >= 3) {
        SoftwareRaster::drawVerticalLineAlpha(x, y + 1, h - 2, color, alpha);
        SoftwareRaster::drawVerticalLineAlpha(x + w - 1, y + 1, h - 2, color, alpha);
    }
}

// client!kb.a ([I)V
void SoftwareRaster::restoreClip(jvm::JArray<jint> clip) {
    SoftwareRaster::clipLeft = clip[0];
    SoftwareRaster::clipTop = clip[1];
    SoftwareRaster::clipRight = clip[2];
    SoftwareRaster::clipBottom = clip[3];
    SoftwareRaster::clearLineMasks();
}

// client!kb.a (IIII)V
void SoftwareRaster::drawHorizontalLine(jint x, jint y, jint length, jint color) {
    if ((y < SoftwareRaster::clipTop) || (y >= SoftwareRaster::clipBottom)) {
        return;
    }
    if (x < SoftwareRaster::clipLeft) {
        length -= SoftwareRaster::clipLeft - x;
        x = SoftwareRaster::clipLeft;
    }
    if (x + length > SoftwareRaster::clipRight) {
        length = SoftwareRaster::clipRight - x;
    }
    jint offset = x + y * SoftwareRaster::width;
    for (jint i = 0; i < length; i++) {
        SoftwareRaster::pixels[offset + i] = color;
    }
}

// client!kb.b (IIII)V
void SoftwareRaster::drawVerticalLine(jint x, jint y, jint length, jint color) {
    if ((x < SoftwareRaster::clipLeft) || (x >= SoftwareRaster::clipRight)) {
        return;
    }
    if (y < SoftwareRaster::clipTop) {
        length -= SoftwareRaster::clipTop - y;
        y = SoftwareRaster::clipTop;
    }
    if (y + length > SoftwareRaster::clipBottom) {
        length = SoftwareRaster::clipBottom - y;
    }
    jint offset = x + y * SoftwareRaster::width;
    for (jint i = 0; i < length; i++) {
        SoftwareRaster::pixels[offset + i * SoftwareRaster::width] = color;
    }
}

// client!kb.a ([III)V
void SoftwareRaster::setSize(jvm::JArray<jint> pixelData, jint w, jint h) {
    SoftwareRaster::pixels = pixelData;
    SoftwareRaster::width = w;
    SoftwareRaster::height = h;
    SoftwareRaster::setClip(0, 0, w, h);
}

// client!kb.b ()V
void SoftwareRaster::clear() {
    jint i = 0;
    jint end = SoftwareRaster::width * SoftwareRaster::height - 7;
    while (i < end) {
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
        SoftwareRaster::pixels[i++] = 0;
    }
    end += 7;
    while (i < end) {
        SoftwareRaster::pixels[i++] = 0;
    }
}

void SoftwareRaster::clear(jint color) {
    for (jint i = 0; i < SoftwareRaster::width * SoftwareRaster::height; ++i) {
        SoftwareRaster::pixels[i] = color;
    }
}

// client!kb.b (IIIII)V
void SoftwareRaster::drawHorizontalLineAlpha(jint x, jint y, jint length, jint color, jint alpha) {
    if ((y < SoftwareRaster::clipTop) || (y >= SoftwareRaster::clipBottom)) {
        return;
    }
    if (x < SoftwareRaster::clipLeft) {
        length -= SoftwareRaster::clipLeft - x;
        x = SoftwareRaster::clipLeft;
    }
    if (x + length > SoftwareRaster::clipRight) {
        length = SoftwareRaster::clipRight - x;
    }
    jint invAlpha = 256 - alpha;
    jint srcR = ((color >> 16) & 0xFF) * alpha;
    jint srcG = ((color >> 8) & 0xFF) * alpha;
    jint srcB = (color & 0xFF) * alpha;
    jint offset = x + y * SoftwareRaster::width;
    for (jint i = 0; i < length; i++) {
        jint dstR = ((SoftwareRaster::pixels[offset] >> 16) & 0xFF) * invAlpha;
        jint dstG = ((SoftwareRaster::pixels[offset] >> 8) & 0xFF) * invAlpha;
        jint dstB = (SoftwareRaster::pixels[offset] & 0xFF) * invAlpha;
        jint blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
        SoftwareRaster::pixels[offset++] = blended;
    }
}

// client!kb.c (IIIIII)V
void SoftwareRaster::drawThickLine(jint x1, jint y1, jint x2, jint y2, jint color, jint thickness) {
    jint dx = x2 - x1;
    jint dy = y2 - y1;
    jint absDx = dx >= 0 ? dx : -dx;
    jint absDy = dy >= 0 ? dy : -dy;
    jint steps = absDx;
    if (absDx < absDy) {
        steps = absDy;
    }
    if (steps == 0) {
        return;
    }
    jint xStep = jvm::idiv((dx << 16), steps);
    jint yStep = jvm::idiv((dy << 16), steps);
    if (yStep <= xStep) {
        xStep = -xStep;
    } else {
        yStep = -yStep;
    }
    jint perpX1 = (thickness * yStep) >> 17;
    jint perpX2 = (thickness * yStep + 1) >> 17;
    jint perpY1 = (thickness * xStep) >> 17;
    jint perpY2 = (thickness * xStep + 1) >> 17;
    jint originX = x1 - Rasteriser::getOffsetRemainder();
    jint originY = y1 - Rasteriser::getOffset();
    jint ax = originX + perpX1;
    jint bx = originX - perpX2;
    jint cx = originX + dx - perpX2;
    jint dx2 = originX + dx + perpX1;
    jint ay = originY + perpY1;
    jint by = originY - perpY2;
    jint cy = originY + dy - perpY2;
    jint dy2 = originY + dy + perpY1;
    Rasteriser::testPoints(ax, bx, cx);
    Rasteriser::fillTriangle(ay, by, cy, ax, bx, cx, color);
    Rasteriser::testPoints(ax, cx, dx2);
    Rasteriser::fillTriangle(ay, cy, dy2, ax, cx, dx2, color);
}

// client!kb.c (IIIII)V
void SoftwareRaster::fillRect(jint x, jint y, jint w, jint h, jint color) {
    if (x < SoftwareRaster::clipLeft) {
        w -= SoftwareRaster::clipLeft - x;
        x = SoftwareRaster::clipLeft;
    }
    if (y < SoftwareRaster::clipTop) {
        h -= SoftwareRaster::clipTop - y;
        y = SoftwareRaster::clipTop;
    }
    if (x + w > SoftwareRaster::clipRight) {
        w = SoftwareRaster::clipRight - x;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h = SoftwareRaster::clipBottom - y;
    }
    jint stride = SoftwareRaster::width - w;
    jint offset = x + y * SoftwareRaster::width;
    for (jint row = -h; row < 0; row++) {
        for (jint col = -w; col < 0; col++) {
            SoftwareRaster::pixels[offset++] = color;
        }
        offset += stride;
    }
}

// client!kb.c (IIII)V
void SoftwareRaster::setClip(jint left, jint top, jint right, jint bottom) {
    if (left < 0) {
        left = 0;
    }
    if (top < 0) {
        top = 0;
    }
    if (right > SoftwareRaster::width) {
        right = SoftwareRaster::width;
    }
    if (bottom > SoftwareRaster::height) {
        bottom = SoftwareRaster::height;
    }
    SoftwareRaster::clipLeft = left;
    SoftwareRaster::clipTop = top;
    SoftwareRaster::clipRight = right;
    SoftwareRaster::clipBottom = bottom;
    SoftwareRaster::clearLineMasks();
}

// client!kb.b ([I)V
void SoftwareRaster::saveClip(jvm::JArray<jint> clip) {
    clip[0] = SoftwareRaster::clipLeft;
    clip[1] = SoftwareRaster::clipTop;
    clip[2] = SoftwareRaster::clipRight;
    clip[3] = SoftwareRaster::clipBottom;
}

// client!kb.d (IIII)V
void SoftwareRaster::shrinkClip(jint left, jint top, jint right, jint bottom) {
    if (SoftwareRaster::clipLeft < left) {
        SoftwareRaster::clipLeft = left;
    }
    if (SoftwareRaster::clipTop < top) {
        SoftwareRaster::clipTop = top;
    }
    if (SoftwareRaster::clipRight > right) {
        SoftwareRaster::clipRight = right;
    }
    if (SoftwareRaster::clipBottom > bottom) {
        SoftwareRaster::clipBottom = bottom;
    }
    SoftwareRaster::clearLineMasks();
}

// client!kb.d (IIIII)V
void SoftwareRaster::drawVerticalLineAlpha(jint x, jint y, jint length, jint color, jint alpha) {
    if ((x < SoftwareRaster::clipLeft) || (x >= SoftwareRaster::clipRight)) {
        return;
    }
    if (y < SoftwareRaster::clipTop) {
        length -= SoftwareRaster::clipTop - y;
        y = SoftwareRaster::clipTop;
    }
    if (y + length > SoftwareRaster::clipBottom) {
        length = SoftwareRaster::clipBottom - y;
    }
    jint invAlpha = 256 - alpha;
    jint srcR = ((color >> 16) & 0xFF) * alpha;
    jint srcG = ((color >> 8) & 0xFF) * alpha;
    jint srcB = (color & 0xFF) * alpha;
    jint offset = x + y * SoftwareRaster::width;
    for (jint i = 0; i < length; i++) {
        jint dstR = ((SoftwareRaster::pixels[offset] >> 16) & 0xFF) * invAlpha;
        jint dstG = ((SoftwareRaster::pixels[offset] >> 8) & 0xFF) * invAlpha;
        jint dstB = (SoftwareRaster::pixels[offset] & 0xFF) * invAlpha;
        jint blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
        SoftwareRaster::pixels[offset] = blended;
        offset += SoftwareRaster::width;
    }
}

// client!kb.e (IIIII)V
void SoftwareRaster::drawLine(jint x1, jint y1, jint x2, jint y2, jint color) {
    x2 -= x1;
    y2 -= y1;
    if (y2 == 0) {
        if (x2 >= 0) {
            SoftwareRaster::drawHorizontalLine(x1, y1, x2 + 1, color);
        } else {
            SoftwareRaster::drawHorizontalLine(x1 + x2, y1, 1 - x2, color);
        }
    } else if (x2 != 0) {
        if (x2 + y2 < 0) {
            x1 += x2;
            x2 = -x2;
            y1 += y2;
            y2 = -y2;
        }
        jint step = 0;
        jint coord = 0;
        if (x2 > y2) {
            y1 <<= 16;
            y1 += 32768;
            jint scaledDy = y2 << 16;
            step = jvm::d2i(std::floor((jdouble)scaledDy / (jdouble)x2 + 0.5));
            x2 += x1;
            if (x1 < SoftwareRaster::clipLeft) {
                y1 += step * (SoftwareRaster::clipLeft - x1);
                x1 = SoftwareRaster::clipLeft;
            }
            if (x2 >= SoftwareRaster::clipRight) {
                x2 = SoftwareRaster::clipRight - 1;
            }
            while (x1 <= x2) {
                coord = y1 >> 16;
                if (coord >= SoftwareRaster::clipTop && coord < SoftwareRaster::clipBottom) {
                    SoftwareRaster::pixels[x1 + coord * SoftwareRaster::width] = color;
                }
                y1 += step;
                x1++;
            }
        } else {
            x1 <<= 16;
            x1 += 32768;
            jint scaledDx = x2 << 16;
            step = jvm::d2i(std::floor((jdouble)scaledDx / (jdouble)y2 + 0.5));
            y2 += y1;
            if (y1 < SoftwareRaster::clipTop) {
                x1 += step * (SoftwareRaster::clipTop - y1);
                y1 = SoftwareRaster::clipTop;
            }
            if (y2 >= SoftwareRaster::clipBottom) {
                y2 = SoftwareRaster::clipBottom - 1;
            }
            while (y1 <= y2) {
                coord = x1 >> 16;
                if (coord >= SoftwareRaster::clipLeft && coord < SoftwareRaster::clipRight) {
                    SoftwareRaster::pixels[coord + y1 * SoftwareRaster::width] = color;
                }
                x1 += step;
                y1++;
            }
        }
    } else if (y2 >= 0) {
        SoftwareRaster::drawVerticalLine(x1, y1, y2 + 1, color);
    } else {
        SoftwareRaster::drawVerticalLine(x1, y1 + y2, -y2 + 1, color);
    }
}

// client!kb.e (IIII)V
void SoftwareRaster::fillCircle(jint x, jint y, jint radius) {
    if (radius == 0) {
        SoftwareRaster::drawDot(x, y);
        return;
    }
    if (radius < 0) {
        radius = -radius;
    }
    jint startY = y - radius;
    if (startY < SoftwareRaster::clipTop) {
        startY = SoftwareRaster::clipTop;
    }
    jint endY = y + radius + 1;
    if (endY > SoftwareRaster::clipBottom) {
        endY = SoftwareRaster::clipBottom;
    }
    jint curY = startY;
    jint radiusSq = radius * radius;
    jint halfWidth = 0;
    jint dy = y - startY;
    jint dySq = dy * dy;
    jint innerDySq = dySq - dy;
    if (y > endY) {
        y = endY;
    }
    jint leftX = 0;
    jint rightX = 0;
    jint offset = 0;
    jint px = 0;
    while (curY < y) {
        while ((innerDySq <= radiusSq) || (dySq <= radiusSq)) {
            dySq += halfWidth + halfWidth;
            innerDySq += [&]() -> jint { jint seq1 = halfWidth++; return seq1 + halfWidth; }();
        }
        leftX = x + 1 - halfWidth;
        if (leftX < SoftwareRaster::clipLeft) {
            leftX = SoftwareRaster::clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > SoftwareRaster::clipRight) {
            rightX = SoftwareRaster::clipRight;
        }
        offset = leftX + curY * SoftwareRaster::width;
        for (px = leftX; px < rightX; px++) {
            SoftwareRaster::pixels[offset++] = 16776960;
        }
        curY++;
        dySq -= [&]() -> jint { jint seq2 = dy--; return seq2 + dy; }();
        innerDySq -= dy + dy;
    }
    halfWidth = radius;
    dy = curY - y;
    innerDySq = dy * dy + radiusSq;
    dySq = innerDySq - radius;
    innerDySq -= dy;
    while (curY < endY) {
        while (innerDySq > radiusSq && dySq > radiusSq) {
            innerDySq -= [&]() -> jint { jint seq3 = halfWidth--; return seq3 + halfWidth; }();
            dySq -= halfWidth + halfWidth;
        }
        leftX = x - halfWidth;
        if (leftX < SoftwareRaster::clipLeft) {
            leftX = SoftwareRaster::clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > SoftwareRaster::clipRight - 1) {
            rightX = SoftwareRaster::clipRight - 1;
        }
        offset = leftX + curY * SoftwareRaster::width;
        for (px = leftX; px <= rightX; px++) {
            SoftwareRaster::pixels[offset++] = 16776960;
        }
        curY++;
        innerDySq += dy + dy;
        dySq += [&]() -> jint { jint seq4 = dy++; return seq4 + dy; }();
    }
}

// client!kb.f (IIIII)V
void SoftwareRaster::fillCircleAlpha(jint x, jint y, jint radius, jint alpha) {
    if (alpha == 0) {
        return;
    }
    if (alpha == 256) {
        SoftwareRaster::fillCircle(x, y, radius);
        return;
    }
    jint invAlpha = 256 - alpha;
    jint srcR = alpha * 255;
    jint srcG = alpha * 255;
    jint srcB = alpha * 0;
    jint startY = y - radius;
    if (startY < SoftwareRaster::clipTop) {
        startY = SoftwareRaster::clipTop;
    }
    jint endY = y + radius + 1;
    if (endY > SoftwareRaster::clipBottom) {
        endY = SoftwareRaster::clipBottom;
    }
    jint curY = startY;
    jint radiusSq = radius * radius;
    jint halfWidth = 0;
    jint dy = y - startY;
    jint dySq = dy * dy;
    jint innerDySq = dySq - dy;
    if (y > endY) {
        y = endY;
    }
    jint dstR = 0;
    jint dstG = 0;
    jint dstB = 0;
    jint leftX = 0;
    jint rightX = 0;
    jint offset = 0;
    jint px = 0;
    jint blended = 0;
    while (curY < y) {
        while ((innerDySq <= radiusSq) || (dySq <= radiusSq)) {
            dySq += halfWidth + halfWidth;
            innerDySq += [&]() -> jint { jint seq1 = halfWidth++; return seq1 + halfWidth; }();
        }
        leftX = x + 1 - halfWidth;
        if (leftX < SoftwareRaster::clipLeft) {
            leftX = SoftwareRaster::clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > SoftwareRaster::clipRight) {
            rightX = SoftwareRaster::clipRight;
        }
        offset = leftX + curY * SoftwareRaster::width;
        for (px = leftX; px < rightX; px++) {
            dstR = ((SoftwareRaster::pixels[offset] >> 16) & 0xFF) * invAlpha;
            dstG = ((SoftwareRaster::pixels[offset] >> 8) & 0xFF) * invAlpha;
            dstB = (SoftwareRaster::pixels[offset] & 0xFF) * invAlpha;
            blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
            SoftwareRaster::pixels[offset++] = blended;
        }
        curY++;
        dySq -= [&]() -> jint { jint seq2 = dy--; return seq2 + dy; }();
        innerDySq -= dy + dy;
    }
    halfWidth = radius;
    dy = -dy;
    innerDySq = dy * dy + radiusSq;
    dySq = innerDySq - radius;
    innerDySq -= dy;
    while (curY < endY) {
        while (innerDySq > radiusSq && dySq > radiusSq) {
            innerDySq -= [&]() -> jint { jint seq3 = halfWidth--; return seq3 + halfWidth; }();
            dySq -= halfWidth + halfWidth;
        }
        leftX = x - halfWidth;
        if (leftX < SoftwareRaster::clipLeft) {
            leftX = SoftwareRaster::clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > SoftwareRaster::clipRight - 1) {
            rightX = SoftwareRaster::clipRight - 1;
        }
        offset = leftX + curY * SoftwareRaster::width;
        for (px = leftX; px <= rightX; px++) {
            dstR = ((SoftwareRaster::pixels[offset] >> 16) & 0xFF) * invAlpha;
            dstG = ((SoftwareRaster::pixels[offset] >> 8) & 0xFF) * invAlpha;
            dstB = (SoftwareRaster::pixels[offset] & 0xFF) * invAlpha;
            blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
            SoftwareRaster::pixels[offset++] = blended;
        }
        curY++;
        innerDySq += dy + dy;
        dySq += [&]() -> jint { jint seq4 = dy++; return seq4 + dy; }();
    }
}

// client!kb.c ()V
void SoftwareRaster::resetClip() {
    SoftwareRaster::clipLeft = 0;
    SoftwareRaster::clipTop = 0;
    SoftwareRaster::clipRight = SoftwareRaster::width;
    SoftwareRaster::clipBottom = SoftwareRaster::height;
    SoftwareRaster::clearLineMasks();
}

// client!kb.a (III[I[I)V
void SoftwareRaster::clearMaskedRegion(jint x, jint y, jvm::JArray<jint> starts, jvm::JArray<jint> widths) {
    jint rowOffset = x + y * SoftwareRaster::width;
    for (jint i = 0; i < starts.length(); i++) {
        jint offset = rowOffset + starts[i];
        for (jint j = -widths[i]; j < 0; j++) {
            SoftwareRaster::pixels[offset++] = 0;
        }
        rowOffset += SoftwareRaster::width;
    }
}


} // namespace rt4
