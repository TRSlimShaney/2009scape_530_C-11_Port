#include "rt4/SoftwareRaster.h"

#include <cmath>

#include "rt4/FrameBuffer.h"
#include "rt4/Rasteriser.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int SoftwareRaster::width;
int SoftwareRaster::height;
jvm::JArray<int> SoftwareRaster::lineMaskStarts;
jvm::JArray<int> SoftwareRaster::lineMaskWidths;
jvm::JArray<int> SoftwareRaster::pixels;
int SoftwareRaster::clipLeft = 0;
int SoftwareRaster::clipTop = 0;
int SoftwareRaster::clipRight = 0;
int SoftwareRaster::clipBottom = 0;
jvm::Ref<FrameBuffer> SoftwareRaster::frameBuffer;

SoftwareRaster::SoftwareRaster() {
}

SoftwareRaster::~SoftwareRaster() {
}

void SoftwareRaster::clearLineMasks() {
    lineMaskStarts = nullptr;
    lineMaskWidths = nullptr;
}

void SoftwareRaster::drawRect(int x, int y, int w, int h, int color) {
    drawHorizontalLine(x, y, w, color);
    drawHorizontalLine(x, y + h - 1, w, color);
    drawVerticalLine(x, y, h, color);
    drawVerticalLine(x + w - 1, y, h, color);
}

void SoftwareRaster::fillRectAlpha(int x, int y, int w, int h, int color, int alpha) {
    if (x < clipLeft) {
        w -= clipLeft - x;
        x = clipLeft;
    }
    if (y < clipTop) {
        h -= clipTop - y;
        y = clipTop;
    }
    if (x + w > clipRight) {
        w = clipRight - x;
    }
    if (y + h > clipBottom) {
        h = clipBottom - y;
    }
    int srcColor = ((((color & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * alpha) >> 8) & 0xFF00);
    int invAlpha = 256 - alpha;
    int stride = width - w;
    int offset = x + y * width;
    for (int row = 0; row < h; row++) {
        for (int col = -w; col < 0; col++) {
            int dstColor = pixels[offset];
            int blendedDst = ((((dstColor & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((dstColor & 0xFF00) * invAlpha) >> 8) & 0xFF00);
            pixels[offset++] = srcColor + blendedDst;
        }
        offset += stride;
    }
}

void SoftwareRaster::drawDot(int x, int y) {
    if (x >= clipLeft && y >= clipTop && x < clipRight && y < clipBottom) {
        pixels[x + y * width] = 16776960;
    }
}

void SoftwareRaster::setLineMasks(jvm::JArray<int> starts, jvm::JArray<int> widths) {
    if ((starts.length() != clipBottom - clipTop) || (widths.length() != clipBottom - clipTop)) {
        throw jvm::IllegalArgumentException();
    }
    lineMaskStarts = starts;
    lineMaskWidths = widths;
}

void SoftwareRaster::drawRectAlpha(int x, int y, int w, int h, int color, int alpha) {
    drawHorizontalLineAlpha(x, y, w, color, alpha);
    drawHorizontalLineAlpha(x, y + h - 1, w, color, alpha);
    if (h >= 3) {
        drawVerticalLineAlpha(x, y + 1, h - 2, color, alpha);
        drawVerticalLineAlpha(x + w - 1, y + 1, h - 2, color, alpha);
    }
}

void SoftwareRaster::restoreClip(jvm::JArray<int> clip) {
    clipLeft = clip[0];
    clipTop = clip[1];
    clipRight = clip[2];
    clipBottom = clip[3];
    clearLineMasks();
}

void SoftwareRaster::drawHorizontalLine(int x, int y, int length, int color) {
    if ((y < clipTop) || (y >= clipBottom)) {
        return;
    }
    if (x < clipLeft) {
        length -= clipLeft - x;
        x = clipLeft;
    }
    if (x + length > clipRight) {
        length = clipRight - x;
    }
    int offset = x + y * width;
    for (int i = 0; i < length; i++) {
        pixels[offset + i] = color;
    }
}

void SoftwareRaster::drawVerticalLine(int x, int y, int length, int color) {
    if ((x < clipLeft) || (x >= clipRight)) {
        return;
    }
    if (y < clipTop) {
        length -= clipTop - y;
        y = clipTop;
    }
    if (y + length > clipBottom) {
        length = clipBottom - y;
    }
    int offset = x + y * width;
    for (int i = 0; i < length; i++) {
        pixels[offset + i * width] = color;
    }
}

void SoftwareRaster::setSize(jvm::JArray<int> pixelData, int w, int h) {
    pixels = pixelData;
    width = w;
    height = h;
    setClip(0, 0, w, h);
}

void SoftwareRaster::clear() {
    int i = 0;
    int end = width * height - 7;
    while (i < end) {
        pixels[i++] = 0;
        pixels[i++] = 0;
        pixels[i++] = 0;
        pixels[i++] = 0;
        pixels[i++] = 0;
        pixels[i++] = 0;
        pixels[i++] = 0;
        pixels[i++] = 0;
    }
    end += 7;
    while (i < end) {
        pixels[i++] = 0;
    }
}

void SoftwareRaster::clear(int color) {
    for (int i = 0; i < width * height; ++i) {
        pixels[i] = color;
    }
}

void SoftwareRaster::drawHorizontalLineAlpha(int x, int y, int length, int color, int alpha) {
    if ((y < clipTop) || (y >= clipBottom)) {
        return;
    }
    if (x < clipLeft) {
        length -= clipLeft - x;
        x = clipLeft;
    }
    if (x + length > clipRight) {
        length = clipRight - x;
    }
    int invAlpha = 256 - alpha;
    int srcR = ((color >> 16) & 0xFF) * alpha;
    int srcG = ((color >> 8) & 0xFF) * alpha;
    int srcB = (color & 0xFF) * alpha;
    int offset = x + y * width;
    for (int i = 0; i < length; i++) {
        int dstR = ((pixels[offset] >> 16) & 0xFF) * invAlpha;
        int dstG = ((pixels[offset] >> 8) & 0xFF) * invAlpha;
        int dstB = (pixels[offset] & 0xFF) * invAlpha;
        int blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
        pixels[offset++] = blended;
    }
}

void SoftwareRaster::drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    int absDx = dx >= 0 ? dx : -dx;
    int absDy = dy >= 0 ? dy : -dy;
    int steps = absDx;
    if (absDx < absDy) {
        steps = absDy;
    }
    if (steps == 0) {
        return;
    }
    int xStep = jvm::idiv((dx << 16), steps);
    int yStep = jvm::idiv((dy << 16), steps);
    if (yStep <= xStep) {
        xStep = -xStep;
    } else {
        yStep = -yStep;
    }
    int perpX1 = (thickness * yStep) >> 17;
    int perpX2 = (thickness * yStep + 1) >> 17;
    int perpY1 = (thickness * xStep) >> 17;
    int perpY2 = (thickness * xStep + 1) >> 17;
    int originX = x1 - Rasteriser::getOffsetRemainder();
    int originY = y1 - Rasteriser::getOffset();
    int ax = originX + perpX1;
    int bx = originX - perpX2;
    int cx = originX + dx - perpX2;
    int dx2 = originX + dx + perpX1;
    int ay = originY + perpY1;
    int by = originY - perpY2;
    int cy = originY + dy - perpY2;
    int dy2 = originY + dy + perpY1;
    Rasteriser::testPoints(ax, bx, cx);
    Rasteriser::fillTriangle(ay, by, cy, ax, bx, cx, color);
    Rasteriser::testPoints(ax, cx, dx2);
    Rasteriser::fillTriangle(ay, cy, dy2, ax, cx, dx2, color);
}

void SoftwareRaster::fillRect(int x, int y, int w, int h, int color) {
    if (x < clipLeft) {
        w -= clipLeft - x;
        x = clipLeft;
    }
    if (y < clipTop) {
        h -= clipTop - y;
        y = clipTop;
    }
    if (x + w > clipRight) {
        w = clipRight - x;
    }
    if (y + h > clipBottom) {
        h = clipBottom - y;
    }
    int stride = width - w;
    int offset = x + y * width;
    for (int row = -h; row < 0; row++) {
        for (int col = -w; col < 0; col++) {
            pixels[offset++] = color;
        }
        offset += stride;
    }
}

void SoftwareRaster::setClip(int left, int top, int right, int bottom) {
    if (left < 0) {
        left = 0;
    }
    if (top < 0) {
        top = 0;
    }
    if (right > width) {
        right = width;
    }
    if (bottom > height) {
        bottom = height;
    }
    clipLeft = left;
    clipTop = top;
    clipRight = right;
    clipBottom = bottom;
    clearLineMasks();
}

void SoftwareRaster::saveClip(jvm::JArray<int> clip) {
    clip[0] = clipLeft;
    clip[1] = clipTop;
    clip[2] = clipRight;
    clip[3] = clipBottom;
}

void SoftwareRaster::shrinkClip(int left, int top, int right, int bottom) {
    if (clipLeft < left) {
        clipLeft = left;
    }
    if (clipTop < top) {
        clipTop = top;
    }
    if (clipRight > right) {
        clipRight = right;
    }
    if (clipBottom > bottom) {
        clipBottom = bottom;
    }
    clearLineMasks();
}

void SoftwareRaster::drawVerticalLineAlpha(int x, int y, int length, int color, int alpha) {
    if ((x < clipLeft) || (x >= clipRight)) {
        return;
    }
    if (y < clipTop) {
        length -= clipTop - y;
        y = clipTop;
    }
    if (y + length > clipBottom) {
        length = clipBottom - y;
    }
    int invAlpha = 256 - alpha;
    int srcR = ((color >> 16) & 0xFF) * alpha;
    int srcG = ((color >> 8) & 0xFF) * alpha;
    int srcB = (color & 0xFF) * alpha;
    int offset = x + y * width;
    for (int i = 0; i < length; i++) {
        int dstR = ((pixels[offset] >> 16) & 0xFF) * invAlpha;
        int dstG = ((pixels[offset] >> 8) & 0xFF) * invAlpha;
        int dstB = (pixels[offset] & 0xFF) * invAlpha;
        int blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
        pixels[offset] = blended;
        offset += width;
    }
}

void SoftwareRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    x2 -= x1;
    y2 -= y1;
    if (y2 == 0) {
        if (x2 >= 0) {
            drawHorizontalLine(x1, y1, x2 + 1, color);
        } else {
            drawHorizontalLine(x1 + x2, y1, 1 - x2, color);
        }
    } else if (x2 != 0) {
        if (x2 + y2 < 0) {
            x1 += x2;
            x2 = -x2;
            y1 += y2;
            y2 = -y2;
        }
        int step = 0;
        int coord = 0;
        if (x2 > y2) {
            y1 <<= 16;
            y1 += 32768;
            int scaledDy = y2 << 16;
            step = jvm::d2i(std::floor((double)scaledDy / (double)x2 + 0.5));
            x2 += x1;
            if (x1 < clipLeft) {
                y1 += step * (clipLeft - x1);
                x1 = clipLeft;
            }
            if (x2 >= clipRight) {
                x2 = clipRight - 1;
            }
            while (x1 <= x2) {
                coord = y1 >> 16;
                if (coord >= clipTop && coord < clipBottom) {
                    pixels[x1 + coord * width] = color;
                }
                y1 += step;
                x1++;
            }
        } else {
            x1 <<= 16;
            x1 += 32768;
            int scaledDx = x2 << 16;
            step = jvm::d2i(std::floor((double)scaledDx / (double)y2 + 0.5));
            y2 += y1;
            if (y1 < clipTop) {
                x1 += step * (clipTop - y1);
                y1 = clipTop;
            }
            if (y2 >= clipBottom) {
                y2 = clipBottom - 1;
            }
            while (y1 <= y2) {
                coord = x1 >> 16;
                if (coord >= clipLeft && coord < clipRight) {
                    pixels[coord + y1 * width] = color;
                }
                x1 += step;
                y1++;
            }
        }
    } else if (y2 >= 0) {
        drawVerticalLine(x1, y1, y2 + 1, color);
    } else {
        drawVerticalLine(x1, y1 + y2, -y2 + 1, color);
    }
}

void SoftwareRaster::fillCircle(int x, int y, int radius) {
    if (radius == 0) {
        drawDot(x, y);
        return;
    }
    if (radius < 0) {
        radius = -radius;
    }
    int startY = y - radius;
    if (startY < clipTop) {
        startY = clipTop;
    }
    int endY = y + radius + 1;
    if (endY > clipBottom) {
        endY = clipBottom;
    }
    int curY = startY;
    int radiusSq = radius * radius;
    int halfWidth = 0;
    int dy = y - startY;
    int dySq = dy * dy;
    int innerDySq = dySq - dy;
    if (y > endY) {
        y = endY;
    }
    int leftX = 0;
    int rightX = 0;
    int offset = 0;
    int px = 0;
    while (curY < y) {
        while ((innerDySq <= radiusSq) || (dySq <= radiusSq)) {
            dySq += halfWidth + halfWidth;
            innerDySq += [&]() -> int { int seq1 = halfWidth++; return seq1 + halfWidth; }();
        }
        leftX = x + 1 - halfWidth;
        if (leftX < clipLeft) {
            leftX = clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > clipRight) {
            rightX = clipRight;
        }
        offset = leftX + curY * width;
        for (px = leftX; px < rightX; px++) {
            pixels[offset++] = 16776960;
        }
        curY++;
        dySq -= [&]() -> int { int seq2 = dy--; return seq2 + dy; }();
        innerDySq -= dy + dy;
    }
    halfWidth = radius;
    dy = curY - y;
    innerDySq = dy * dy + radiusSq;
    dySq = innerDySq - radius;
    innerDySq -= dy;
    while (curY < endY) {
        while (innerDySq > radiusSq && dySq > radiusSq) {
            innerDySq -= [&]() -> int { int seq3 = halfWidth--; return seq3 + halfWidth; }();
            dySq -= halfWidth + halfWidth;
        }
        leftX = x - halfWidth;
        if (leftX < clipLeft) {
            leftX = clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > clipRight - 1) {
            rightX = clipRight - 1;
        }
        offset = leftX + curY * width;
        for (px = leftX; px <= rightX; px++) {
            pixels[offset++] = 16776960;
        }
        curY++;
        innerDySq += dy + dy;
        dySq += [&]() -> int { int seq4 = dy++; return seq4 + dy; }();
    }
}

void SoftwareRaster::fillCircleAlpha(int x, int y, int radius, int alpha) {
    if (alpha == 0) {
        return;
    }
    if (alpha == 256) {
        fillCircle(x, y, radius);
        return;
    }
    int invAlpha = 256 - alpha;
    int srcR = alpha * 255;
    int srcG = alpha * 255;
    int srcB = alpha * 0;
    int startY = y - radius;
    if (startY < clipTop) {
        startY = clipTop;
    }
    int endY = y + radius + 1;
    if (endY > clipBottom) {
        endY = clipBottom;
    }
    int curY = startY;
    int radiusSq = radius * radius;
    int halfWidth = 0;
    int dy = y - startY;
    int dySq = dy * dy;
    int innerDySq = dySq - dy;
    if (y > endY) {
        y = endY;
    }
    int dstR = 0;
    int dstG = 0;
    int dstB = 0;
    int leftX = 0;
    int rightX = 0;
    int offset = 0;
    int px = 0;
    int blended = 0;
    while (curY < y) {
        while ((innerDySq <= radiusSq) || (dySq <= radiusSq)) {
            dySq += halfWidth + halfWidth;
            innerDySq += [&]() -> int { int seq1 = halfWidth++; return seq1 + halfWidth; }();
        }
        leftX = x + 1 - halfWidth;
        if (leftX < clipLeft) {
            leftX = clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > clipRight) {
            rightX = clipRight;
        }
        offset = leftX + curY * width;
        for (px = leftX; px < rightX; px++) {
            dstR = ((pixels[offset] >> 16) & 0xFF) * invAlpha;
            dstG = ((pixels[offset] >> 8) & 0xFF) * invAlpha;
            dstB = (pixels[offset] & 0xFF) * invAlpha;
            blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
            pixels[offset++] = blended;
        }
        curY++;
        dySq -= [&]() -> int { int seq2 = dy--; return seq2 + dy; }();
        innerDySq -= dy + dy;
    }
    halfWidth = radius;
    dy = -dy;
    innerDySq = dy * dy + radiusSq;
    dySq = innerDySq - radius;
    innerDySq -= dy;
    while (curY < endY) {
        while (innerDySq > radiusSq && dySq > radiusSq) {
            innerDySq -= [&]() -> int { int seq3 = halfWidth--; return seq3 + halfWidth; }();
            dySq -= halfWidth + halfWidth;
        }
        leftX = x - halfWidth;
        if (leftX < clipLeft) {
            leftX = clipLeft;
        }
        rightX = x + halfWidth;
        if (rightX > clipRight - 1) {
            rightX = clipRight - 1;
        }
        offset = leftX + curY * width;
        for (px = leftX; px <= rightX; px++) {
            dstR = ((pixels[offset] >> 16) & 0xFF) * invAlpha;
            dstG = ((pixels[offset] >> 8) & 0xFF) * invAlpha;
            dstB = (pixels[offset] & 0xFF) * invAlpha;
            blended = (((srcR + dstR) >> 8) << 16) + (((srcG + dstG) >> 8) << 8) + ((srcB + dstB) >> 8);
            pixels[offset++] = blended;
        }
        curY++;
        innerDySq += dy + dy;
        dySq += [&]() -> int { int seq4 = dy++; return seq4 + dy; }();
    }
}

void SoftwareRaster::resetClip() {
    clipLeft = 0;
    clipTop = 0;
    clipRight = width;
    clipBottom = height;
    clearLineMasks();
}

void SoftwareRaster::clearMaskedRegion(int x, int y, jvm::JArray<int> starts, jvm::JArray<int> widths) {
    int rowOffset = x + y * width;
    for (int i = 0; i < starts.length(); i++) {
        int offset = rowOffset + starts[i];
        for (int j = -widths[i]; j < 0; j++) {
            pixels[offset++] = 0;
        }
        rowOffset += width;
    }
}

} // namespace rt4
