#include "graphics/Raster.h"

#include <algorithm>
#include <cstdlib>

#include "core/Arithmetic.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareRaster.h"

namespace rt4 {

void Raster::clear() {
    if (GlRenderer::enabled) GlRaster::clear();
    else SoftwareRaster::clear();
}

void Raster::setClip(int left, int top, int right, int bottom) {
    if (GlRenderer::enabled) GlRaster::setClip(left, top, right, bottom);
    else SoftwareRaster::setClip(left, top, right, bottom);
}

void Raster::shrinkClip(int left, int top, int right, int bottom) {
    if (GlRenderer::enabled) GlRaster::shrinkClip(left, top, right, bottom);
    else SoftwareRaster::shrinkClip(left, top, right, bottom);
}

void Raster::resetClip() {
    if (GlRenderer::enabled) GlRaster::resetClip();
    else SoftwareRaster::resetClip();
}

void Raster::drawHorizontalLine(int x, int y, int length, int color) {
    if (GlRenderer::enabled) GlRaster::drawHorizontalLine(x, y, length, color);
    else SoftwareRaster::drawHorizontalLine(x, y, length, color);
}

void Raster::drawVerticalLine(int x, int y, int length, int color) {
    if (GlRenderer::enabled) GlRaster::drawVerticalLine(x, y, length, color);
    else SoftwareRaster::drawVerticalLine(x, y, length, color);
}

void Raster::drawLine(int x1, int y1, int x2, int y2, int color) {
    if (GlRenderer::enabled) GlRaster::drawLine(x1, y1, x2, y2, color);
    else SoftwareRaster::drawLine(x1, y1, x2, y2, color);
}

void Raster::drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness) {
    if (GlRenderer::enabled) GlRaster::drawThickLine(x1, y1, x2, y2, color, thickness);
    else SoftwareRaster::drawThickLine(x1, y1, x2, y2, color, thickness);
}

void Raster::drawRect(int x, int y, int width, int height, int color) {
    if (GlRenderer::enabled) GlRaster::drawRect(x, y, width, height, color);
    else SoftwareRaster::drawRect(x, y, width, height, color);
}

void Raster::drawRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    if (GlRenderer::enabled) GlRaster::drawRectAlpha(x, y, width, height, color, alpha);
    else SoftwareRaster::drawRectAlpha(x, y, width, height, color, alpha);
}

void Raster::fillRect(int x, int y, int width, int height, int color) {
    if (GlRenderer::enabled) GlRaster::fillRect(x, y, width, height, color);
    else SoftwareRaster::fillRect(x, y, width, height, color);
}

void Raster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    if (GlRenderer::enabled) GlRaster::fillRectAlpha(x, y, width, height, color, alpha);
    else SoftwareRaster::fillRectAlpha(x, y, width, height, color, alpha);
}

ThickLine::ThickLine(int x1, int y1, int x2, int y2, int thickness) {
    const int dx = x2 - x1, dy = y2 - y1;
    const int longest = std::max(std::abs(dx), std::abs(dy));
    // Across the line, 16.16
    int acrossX = divide(dy << 16, longest), acrossY = divide(dx << 16, longest);
    if (acrossX <= acrossY) acrossY = -acrossY;
    else acrossX = -acrossX;
    counterClockwise = acrossX <= acrossY;
    x[0] = x1 + ((thickness * acrossX) >> 17);
    y[0] = y1 + ((thickness * acrossY) >> 17);
    x[1] = x1 - ((thickness * acrossX + 1) >> 17);
    y[1] = y1 - ((thickness * acrossY + 1) >> 17);
    x[2] = x[1] + dx;
    y[2] = y[1] + dy;
    x[3] = x[0] + dx;
    y[3] = y[0] + dy;
}

} // namespace rt4
