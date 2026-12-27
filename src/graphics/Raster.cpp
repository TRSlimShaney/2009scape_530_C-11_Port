#include "graphics/Raster.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdlib>

#include "core/Arithmetic.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareRaster.h"

namespace rt4 {

void Raster::clear(Client& client) {
    if (client.gl.enabled) client.glRaster.clear();
    else client.raster.clear();
}

void Raster::setClip(Client& client, int left, int top, int right, int bottom) {
    if (client.gl.enabled) client.glRaster.setClip(left, top, right, bottom);
    else client.raster.setClip(left, top, right, bottom);
}

void Raster::shrinkClip(Client& client, int left, int top, int right, int bottom) {
    if (client.gl.enabled) client.glRaster.shrinkClip(left, top, right, bottom);
    else client.raster.shrinkClip(left, top, right, bottom);
}

void Raster::resetClip(Client& client) {
    if (client.gl.enabled) client.glRaster.resetClip();
    else client.raster.resetClip();
}

void Raster::drawHorizontalLine(Client& client, int x, int y, int length, int color) {
    if (client.gl.enabled) client.glRaster.drawHorizontalLine(x, y, length, color);
    else client.raster.drawHorizontalLine(x, y, length, color);
}

void Raster::drawVerticalLine(Client& client, int x, int y, int length, int color) {
    if (client.gl.enabled) client.glRaster.drawVerticalLine(x, y, length, color);
    else client.raster.drawVerticalLine(x, y, length, color);
}

void Raster::drawLine(Client& client, int x1, int y1, int x2, int y2, int color) {
    if (client.gl.enabled) client.glRaster.drawLine(x1, y1, x2, y2, color);
    else client.raster.drawLine(x1, y1, x2, y2, color);
}

void Raster::drawThickLine(Client& client, int x1, int y1, int x2, int y2, int color, int thickness) {
    if (client.gl.enabled) client.glRaster.drawThickLine(x1, y1, x2, y2, color, thickness);
    else client.raster.drawThickLine(x1, y1, x2, y2, color, thickness);
}

void Raster::drawRect(Client& client, int x, int y, int width, int height, int color) {
    if (client.gl.enabled) client.glRaster.drawRect(x, y, width, height, color);
    else client.raster.drawRect(x, y, width, height, color);
}

void Raster::drawRectAlpha(Client& client, int x, int y, int width, int height, int color, int alpha) {
    if (client.gl.enabled) client.glRaster.drawRectAlpha(x, y, width, height, color, alpha);
    else SoftwareRaster::drawRectAlpha(client, x, y, width, height, color, alpha);
}

void Raster::fillRect(Client& client, int x, int y, int width, int height, int color) {
    if (client.gl.enabled) client.glRaster.fillRect(x, y, width, height, color);
    else client.raster.fillRect(x, y, width, height, color);
}

void Raster::fillRectAlpha(Client& client, int x, int y, int width, int height, int color, int alpha) {
    if (client.gl.enabled) client.glRaster.fillRectAlpha(x, y, width, height, color, alpha);
    else SoftwareRaster::fillRectAlpha(client, x, y, width, height, color, alpha);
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
