#include "graphics/GlRaster.h"

#include <algorithm>
#include <cstdint>
#include <initializer_list>

#include "client/GameShell.h"
#include "graphics/GlFont.h"
#include "graphics/GlRenderer.h"
#include "graphics/HudFilter.h"
#include "graphics/Raster.h"
#include "platform/OpenGL.h"

namespace rt4 {

int GlRaster::clipLeft = 0;
int GlRaster::clipTop = 0;
int GlRaster::clipRight = 0;
int GlRaster::clipBottom = 0;

namespace {

void setColor(int color, int alpha = 255) {
    glColor4ub((uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color, (uint8_t)std::min(alpha, 255));
}

// GL's lines go through the middle of the pixels, or nearly so.
void place(int x, int y, float middle = 0.3f) { glVertex2f((float)x + middle, (float)GlRenderer::canvasHeight - (float)y - middle); }

void drawLines(GLenum mode, int color, int alpha, std::initializer_list<int> places) {
    GlRenderer::begin2DNoTexture();
    setColor(color, alpha);
    glBegin(mode);
    for (const int* at = places.begin(); at != places.end(); at += 2) place(at[0], at[1]);
    glEnd();
}

// Not in the original: with the HUD enlarged, a rectangle's sides are filled rectangles. GL's lines are a whole
// number of the window's pixels wide, and to either side of their place.
void fillSides(int x, int y, int width, int height, int color, int alpha) {
    if (width <= 0 || height <= 0) return;
    GlRaster::fillRectAlpha(x, y, width, 1, color, alpha);
    if (height > 1) GlRaster::fillRectAlpha(x, y + height - 1, width, 1, color, alpha);
    if (height <= 2) return;
    GlRaster::fillRectAlpha(x, y + 1, 1, height - 2, color, alpha);
    if (width > 1) GlRaster::fillRectAlpha(x + width - 1, y + 1, 1, height - 2, color, alpha);
}

// Has OpenGL draw within the clip only.
void applyClip() {
    glEnable(GL_SCISSOR_TEST);
    if (GlRaster::clipLeft <= GlRaster::clipRight && GlRaster::clipTop <= GlRaster::clipBottom) {
        const int width = GlRaster::clipRight - GlRaster::clipLeft, height = GlRaster::clipBottom - GlRaster::clipTop;
        const GlRenderer::WindowArea area = GlRenderer::windowArea(GlRaster::clipLeft, GlRenderer::canvasHeight - GlRaster::clipBottom, width, height);
        glScissor(area.x, area.y, area.width, area.height);
    } else {
        glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask();
}

// Pixels (0xRRGGBB) through the HUD's filter.
void drawPixelsScaled(const Array<int>& pixels, int x, int y, int width, int height) {
    GlRenderer::begin2DReplace();
    const int texture = platform::OpenGl::newTexture();
    GlRenderer::setTextureId(texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    {
        const HudFilter filter(0, 0, width, height, 0);
        const float left = (float)x, right = left + (float)width, top = (float)(GlRenderer::canvasHeight - y), bottom = top - (float)height;
        glBegin(GL_TRIANGLE_FAN);
        glTexCoord2f(1.0f, 0.0f);
        glVertex2f(right, top);
        glTexCoord2f(0.0f, 0.0f);
        glVertex2f(left, top);
        glTexCoord2f(0.0f, 1.0f);
        glVertex2f(left, bottom);
        glTexCoord2f(1.0f, 1.0f);
        glVertex2f(right, bottom);
        glEnd();
    }
    glEnable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    GlRenderer::setTextureId(-1);
    platform::OpenGl::deleteTexture(texture);
}

} // namespace

void GlRaster::clear() { glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); }

void GlRaster::setClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, 0);
    clipTop = std::max(top, 0);
    clipRight = std::min(right, GlRenderer::canvasWidth);
    clipBottom = std::min(bottom, GlRenderer::canvasHeight);
    applyClip();
}

void GlRaster::shrinkClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, clipLeft);
    clipTop = std::max(top, clipTop);
    clipRight = std::min(right, clipRight);
    clipBottom = std::min(bottom, clipBottom);
    applyClip();
}

void GlRaster::resetClip() {
    clipLeft = 0;
    clipTop = 0;
    clipRight = GlRenderer::canvasWidth;
    clipBottom = GlRenderer::canvasHeight;
    glDisable(GL_SCISSOR_TEST);
    GlFont::clearLineMask();
}

void GlRaster::drawHorizontalLine(int x, int y, int length, int color) {
    if (GameShell::hudScaled()) fillRect(x, y, length, 1, color);
    else drawLines(GL_LINES, color, 255, {x, y, x + length, y});
}

void GlRaster::drawVerticalLine(int x, int y, int length, int color) {
    if (GameShell::hudScaled()) fillRect(x, y, 1, length, color);
    else drawLines(GL_LINES, color, 255, {x, y, x, y + length});
}

void GlRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    GlRenderer::begin2DNoTexture();
    setColor(color);
    const float middle = GameShell::hudScaled() ? 0.5f : 0.3f;
    glBegin(GL_LINE_LOOP);
    place(x1, y1, middle);
    place(x2, y2, middle);
    glEnd();
}

void GlRaster::drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness) {
    if (x1 == x2 && y1 == y2) return;
    const ThickLine line(x1, y1, x2, y2, thickness);
    GlRenderer::begin2DNoTexture();
    setColor(color);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++) {
        const int corner = line.counterClockwise ? 3 - i : i;
        glVertex2f((float)line.x[corner], (float)(GlRenderer::canvasHeight - line.y[corner]));
    }
    glEnd();
}

void GlRaster::drawRect(int x, int y, int width, int height, int color) { drawRectAlpha(x, y, width, height, color, 255); }

void GlRaster::drawRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    const int right = x + width - 1, bottom = y + height - 1;
    if (GameShell::hudScaled()) fillSides(x, y, width, height, color, alpha);
    else drawLines(GL_LINE_LOOP, color, alpha, {x, y, x, bottom, right, bottom, right, y});
}

void GlRaster::fillRect(int x, int y, int width, int height, int color) { fillRectAlpha(x, y, width, height, color, 255); }

void GlRaster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    GlRenderer::begin2DNoTexture();
    setColor(color, alpha);
    glBegin(GL_TRIANGLE_FAN);
    place(x, y, 0.0f);
    place(x, y + height, 0.0f);
    place(x + width, y + height, 0.0f);
    place(x + width, y, 0.0f);
    glEnd();
}

void GlRaster::drawPixels(const Array<int>& pixels, int x, int y, int width, int height) {
    if (GameShell::hudScaled()) {
        drawPixelsScaled(pixels, x, y, width, height);
        return;
    }
    GlRenderer::begin2DNoTexture();
    glRasterPos2i(x, GlRenderer::canvasHeight - y);
    glPixelZoom((float)GameShell::canvasScale, (float)(-GameShell::canvasScale));
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glDrawPixels(width, height, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
    glPixelZoom(1.0f, 1.0f);
    glEnable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
}

} // namespace rt4
