#include "graphics/SoftwareRaster.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "core/Arithmetic.h"
#include "graphics/FrameBuffer.h"
#include "graphics/Raster.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareBlit.h"

namespace rt4 {

int SoftwareRaster::width;
int SoftwareRaster::height;
Array<int> SoftwareRaster::lineMaskStarts;
Array<int> SoftwareRaster::lineMaskWidths;
Array<int> SoftwareRaster::pixels;
int SoftwareRaster::clipLeft = 0;
int SoftwareRaster::clipTop = 0;
int SoftwareRaster::clipRight = 0;
int SoftwareRaster::clipBottom = 0;
Ref<FrameBuffer> SoftwareRaster::frameBuffer;

namespace {

void fillRow(int x, int y, int length, int color) {
    if (length > 0) std::fill_n(blit::targetRow(x, y), length, color);
}

// put(int& pixel) for each pixel of a rectangle that is inside the clip
template <typename Put>
void eachPixel(int x, int y, int width, int height, const Put& put) {
    const blit::Clipped area(x, y, width, height);
    for (int row = 0; row < area.height; row++) {
        int* const pixels = blit::targetRow(area.x, area.y + row);
        for (int i = 0; i < area.width; i++) put(pixels[i]);
    }
}

void blendRect(int x, int y, int width, int height, int color, int alpha) {
    eachPixel(x, y, width, height, [=](int& pixel) { pixel = blit::blend(color, pixel, alpha) & 0xFFFFFF; });
}

} // namespace

void SoftwareRaster::setSize(const Array<int>& pixels, int width, int height) {
    SoftwareRaster::pixels = pixels;
    SoftwareRaster::width = width;
    SoftwareRaster::height = height;
    resetClip();
}

void SoftwareRaster::clear() { std::fill_n(pixels.data(), width * height, 0); }

void SoftwareRaster::setClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, 0);
    clipTop = std::max(top, 0);
    clipRight = std::min(right, width);
    clipBottom = std::min(bottom, height);
    clearLineMasks();
}

void SoftwareRaster::shrinkClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, clipLeft);
    clipTop = std::max(top, clipTop);
    clipRight = std::min(right, clipRight);
    clipBottom = std::min(bottom, clipBottom);
    clearLineMasks();
}

void SoftwareRaster::resetClip() { setClip(0, 0, width, height); }

SoftwareRaster::SavedTarget::~SavedTarget() {
    setSize(pixels_, width_, height_);
    clipLeft = left_;
    clipTop = top_;
    clipRight = right_;
    clipBottom = bottom_;
}

void SoftwareRaster::setLineMasks(const Array<int>& starts, const Array<int>& widths) {
    if (starts.length() != clipBottom - clipTop || widths.length() != clipBottom - clipTop) throw jvm::IllegalArgumentException();
    lineMaskStarts = starts;
    lineMaskWidths = widths;
}

void SoftwareRaster::clearLineMasks() {
    lineMaskStarts = nullptr;
    lineMaskWidths = nullptr;
}

void SoftwareRaster::drawHorizontalLine(int x, int y, int length, int color) { fillRect(x, y, length, 1, color); }
void SoftwareRaster::drawVerticalLine(int x, int y, int length, int color) { fillRect(x, y, 1, length, color); }

void SoftwareRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    if (y1 == y2) {
        drawHorizontalLine(std::min(x1, x2), y1, std::abs(x2 - x1) + 1, color);
        return;
    }
    if (x1 == x2) {
        drawVerticalLine(x1, std::min(y1, y2), std::abs(y2 - y1) + 1, color);
        return;
    }
    if (x2 - x1 + y2 - y1 < 0) {
        std::swap(x1, x2);
        std::swap(y1, y2);
    }
    // One pixel for each step along the longer side; the place on the other side is 16.16
    const auto step = [](int across, int along) { return truncToInt(std::floor((double)(across << 16) / (double)along + 0.5)); };
    if (x2 - x1 > y2 - y1) {
        const int stepY = step(y2 - y1, x2 - x1);
        const int first = std::max(x1, clipLeft), last = std::min(x2, clipRight - 1);
        int y = (y1 << 16) + 32768 + stepY * (first - x1);
        for (int x = first; x <= last; x++, y += stepY)
            if (y >> 16 >= clipTop && y >> 16 < clipBottom) *blit::targetRow(x, y >> 16) = color;
    } else {
        const int stepX = step(x2 - x1, y2 - y1);
        const int first = std::max(y1, clipTop), last = std::min(y2, clipBottom - 1);
        int x = (x1 << 16) + 32768 + stepX * (first - y1);
        for (int y = first; y <= last; y++, x += stepX)
            if (x >> 16 >= clipLeft && x >> 16 < clipRight) *blit::targetRow(x >> 16, y) = color;
    }
}

void SoftwareRaster::drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness) {
    if (x1 == x2 && y1 == y2) return;
    const int offsetX = Rasteriser::getOffsetRemainder(), offsetY = Rasteriser::getOffset();
    const ThickLine line(x1 - offsetX, y1 - offsetY, x2 - offsetX, y2 - offsetY, thickness);
    for (int i = 1; i <= 2; i++) {
        Rasteriser::testPoints(line.x[0], line.x[i], line.x[i + 1]);
        Rasteriser::fillTriangle(line.y[0], line.y[i], line.y[i + 1], line.x[0], line.x[i], line.x[i + 1], color);
    }
}

void SoftwareRaster::drawRect(int x, int y, int width, int height, int color) {
    drawHorizontalLine(x, y, width, color);
    drawHorizontalLine(x, y + height - 1, width, color);
    drawVerticalLine(x, y, height, color);
    drawVerticalLine(x + width - 1, y, height, color);
}

void SoftwareRaster::drawRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    blendRect(x, y, width, 1, color, alpha);
    blendRect(x, y + height - 1, width, 1, color, alpha);
    if (height < 3) return;
    blendRect(x, y + 1, 1, height - 2, color, alpha);
    blendRect(x + width - 1, y + 1, 1, height - 2, color, alpha);
}

void SoftwareRaster::fillRect(int x, int y, int width, int height, int color) {
    const blit::Clipped area(x, y, width, height);
    for (int row = 0; row < area.height; row++) fillRow(area.x, area.y + row, area.width, color);
}

void SoftwareRaster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    // Rounded down twice, unlike blend
    const int part = blit::scale(color, alpha) & 0xFFFFFF, rest = 256 - alpha;
    eachPixel(x, y, width, height, [=](int& pixel) { pixel = (blit::scale(pixel, rest) & 0xFFFFFF) + part; });
}

void SoftwareRaster::fillCircleAlpha(int x, int y, int radius, int color, int alpha) {
    if (alpha == 0) return;
    int half = radius;  // of the row's width
    for (int row = 0; row <= radius; row++) {
        while (half * half + row * row - row > radius * radius && half * half - half + row * row > radius * radius) half--;
        blendRect(x - half, y + row, half * 2 + 1, 1, color, alpha);
        if (row > 0) blendRect(x - half, y - row, half * 2 + 1, 1, color, alpha);
    }
}

void SoftwareRaster::clearMasked(int x, int y, const Array<int>& starts, const Array<int>& widths) {
    for (int i = 0; i < starts.length(); i++) fillRow(x + starts[i], y + i, widths[i], 0);
}

} // namespace rt4
