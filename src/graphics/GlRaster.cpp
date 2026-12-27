#include "graphics/GlRaster.h"

#include "client/Client.h"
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


namespace {

void setColor(int color, int alpha = 255) {
    glColor4ub((uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color, (uint8_t)std::min(alpha, 255));
}

// GL's lines go through the middle of the pixels, or nearly so.
void place(int x, int y, float middle = 0.3f) { glVertex2f((float)x + middle, (float)theClient().gl.canvasHeight - (float)y - middle); }

void drawLines(GLenum mode, int color, int alpha, std::initializer_list<int> places) {
    theClient().gl.begin2DNoTexture();
    setColor(color, alpha);
    glBegin(mode);
    for (const int* at = places.begin(); at != places.end(); at += 2) place(at[0], at[1]);
    glEnd();
}

// Not in the original: with the HUD enlarged, a rectangle's sides are filled rectangles. GL's lines are a whole
// number of the window's pixels wide, and to either side of their place.
void fillSides(int x, int y, int width, int height, int color, int alpha) {
    if (width <= 0 || height <= 0) return;
    theClient().glRaster.fillRectAlpha(x, y, width, 1, color, alpha);
    if (height > 1) theClient().glRaster.fillRectAlpha(x, y + height - 1, width, 1, color, alpha);
    if (height <= 2) return;
    theClient().glRaster.fillRectAlpha(x, y + 1, 1, height - 2, color, alpha);
    if (width > 1) theClient().glRaster.fillRectAlpha(x + width - 1, y + 1, 1, height - 2, color, alpha);
}

// Has OpenGL draw within the clip only.
void applyClip() {
    glEnable(GL_SCISSOR_TEST);
    if (theClient().glRaster.clipLeft <= theClient().glRaster.clipRight && theClient().glRaster.clipTop <= theClient().glRaster.clipBottom) {
        const int width = theClient().glRaster.clipRight - theClient().glRaster.clipLeft, height = theClient().glRaster.clipBottom - theClient().glRaster.clipTop;
        const GlRenderer::WindowArea area = theClient().gl.windowArea(theClient().glRaster.clipLeft, theClient().gl.canvasHeight - theClient().glRaster.clipBottom, width, height);
        glScissor(area.x, area.y, area.width, area.height);
    } else {
        glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask();
}

// Pixels (0xRRGGBB) through the HUD's filter.
void drawPixelsScaled(const Array<int>& pixels, int x, int y, int width, int height) {
    theClient().gl.begin2DReplace();
    const int texture = platform::OpenGl::newTexture();
    theClient().gl.setTextureId(texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    {
        const HudFilter filter(0, 0, width, height, 0);
        const float left = (float)x, right = left + (float)width, top = (float)(theClient().gl.canvasHeight - y), bottom = top - (float)height;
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
    theClient().gl.setTextureId(-1);
    platform::OpenGl::deleteTexture(texture);
}

} // namespace

void GlRaster::clear() { glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); }

void GlRaster::setClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, 0);
    clipTop = std::max(top, 0);
    clipRight = std::min(right, theClient().gl.canvasWidth);
    clipBottom = std::min(bottom, theClient().gl.canvasHeight);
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
    clipRight = theClient().gl.canvasWidth;
    clipBottom = theClient().gl.canvasHeight;
    glDisable(GL_SCISSOR_TEST);
    GlFont::clearLineMask();
}

void GlRaster::drawHorizontalLine(int x, int y, int length, int color) {
    if (theClient().hudScaled()) fillRect(x, y, length, 1, color);
    else drawLines(GL_LINES, color, 255, {x, y, x + length, y});
}

void GlRaster::drawVerticalLine(int x, int y, int length, int color) {
    if (theClient().hudScaled()) fillRect(x, y, 1, length, color);
    else drawLines(GL_LINES, color, 255, {x, y, x, y + length});
}

void GlRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    theClient().gl.begin2DNoTexture();
    setColor(color);
    const float middle = theClient().hudScaled() ? 0.5f : 0.3f;
    glBegin(GL_LINE_LOOP);
    place(x1, y1, middle);
    place(x2, y2, middle);
    glEnd();
}

void GlRaster::drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness) {
    if (x1 == x2 && y1 == y2) return;
    const ThickLine line(x1, y1, x2, y2, thickness);
    theClient().gl.begin2DNoTexture();
    setColor(color);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++) {
        const int corner = line.counterClockwise ? 3 - i : i;
        glVertex2f((float)line.x[corner], (float)(theClient().gl.canvasHeight - line.y[corner]));
    }
    glEnd();
}

void GlRaster::drawRect(int x, int y, int width, int height, int color) { drawRectAlpha(x, y, width, height, color, 255); }

void GlRaster::drawRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    const int right = x + width - 1, bottom = y + height - 1;
    if (theClient().hudScaled()) fillSides(x, y, width, height, color, alpha);
    else drawLines(GL_LINE_LOOP, color, alpha, {x, y, x, bottom, right, bottom, right, y});
}

void GlRaster::fillRect(int x, int y, int width, int height, int color) { fillRectAlpha(x, y, width, height, color, 255); }

void GlRaster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    theClient().gl.begin2DNoTexture();
    setColor(color, alpha);
    glBegin(GL_TRIANGLE_FAN);
    place(x, y, 0.0f);
    place(x, y + height, 0.0f);
    place(x + width, y + height, 0.0f);
    place(x + width, y, 0.0f);
    glEnd();
}

void GlRaster::drawPixels(const Array<int>& pixels, int x, int y, int width, int height) {
    if (theClient().hudScaled()) {
        drawPixelsScaled(pixels, x, y, width, height);
        return;
    }
    theClient().gl.begin2DNoTexture();
    glRasterPos2i(x, theClient().gl.canvasHeight - y);
    glPixelZoom((float)theClient().canvasScale, (float)(-theClient().canvasScale));
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glDrawPixels(width, height, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
    glPixelZoom(1.0f, 1.0f);
    glEnable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
}

} // namespace rt4
