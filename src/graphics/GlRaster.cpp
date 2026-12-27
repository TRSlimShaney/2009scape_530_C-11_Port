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
void place(Client& client, int x, int y, float middle = 0.3f) { glVertex2f((float)x + middle, (float)client.gl.canvasHeight - (float)y - middle); }

void drawLines(Client& client, GLenum mode, int color, int alpha, std::initializer_list<int> places) {
    client.gl.begin2DNoTexture();
    setColor(color, alpha);
    glBegin(mode);
    for (const int* at = places.begin(); at != places.end(); at += 2) place(client, at[0], at[1]);
    glEnd();
}

// Not in the original: with the HUD enlarged, a rectangle's sides are filled rectangles. GL's lines are a whole
// number of the window's pixels wide, and to either side of their place.
void fillSides(Client& client, int x, int y, int width, int height, int color, int alpha) {
    if (width <= 0 || height <= 0) return;
    client.glRaster.fillRectAlpha(x, y, width, 1, color, alpha);
    if (height > 1) client.glRaster.fillRectAlpha(x, y + height - 1, width, 1, color, alpha);
    if (height <= 2) return;
    client.glRaster.fillRectAlpha(x, y + 1, 1, height - 2, color, alpha);
    if (width > 1) client.glRaster.fillRectAlpha(x + width - 1, y + 1, 1, height - 2, color, alpha);
}

// Has OpenGL draw within the clip only.
void applyClip(Client& client) {
    glEnable(GL_SCISSOR_TEST);
    if (client.glRaster.clipLeft <= client.glRaster.clipRight && client.glRaster.clipTop <= client.glRaster.clipBottom) {
        const int width = client.glRaster.clipRight - client.glRaster.clipLeft, height = client.glRaster.clipBottom - client.glRaster.clipTop;
        const GlRenderer::WindowArea area = client.gl.windowArea(client.glRaster.clipLeft, client.gl.canvasHeight - client.glRaster.clipBottom, width, height);
        glScissor(area.x, area.y, area.width, area.height);
    } else {
        glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask(client);
}

// Pixels (0xRRGGBB) through the HUD's filter.
void drawPixelsScaled(Client& client, const Array<int>& pixels, int x, int y, int width, int height) {
    client.gl.begin2DReplace();
    const int texture = platform::OpenGl::newTexture();
    client.gl.setTextureId(texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    {
        const HudFilter filter(client, 0, 0, width, height, 0);
        const float left = (float)x, right = left + (float)width, top = (float)(client.gl.canvasHeight - y), bottom = top - (float)height;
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
    client.gl.setTextureId(-1);
    platform::OpenGl::deleteTexture(texture);
}

} // namespace

void GlRaster::clear() { glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT); }

void GlRaster::setClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, 0);
    clipTop = std::max(top, 0);
    clipRight = std::min(right, client_.gl.canvasWidth);
    clipBottom = std::min(bottom, client_.gl.canvasHeight);
    applyClip(client_);
}

void GlRaster::shrinkClip(int left, int top, int right, int bottom) {
    clipLeft = std::max(left, clipLeft);
    clipTop = std::max(top, clipTop);
    clipRight = std::min(right, clipRight);
    clipBottom = std::min(bottom, clipBottom);
    applyClip(client_);
}

void GlRaster::resetClip() {
    clipLeft = 0;
    clipTop = 0;
    clipRight = client_.gl.canvasWidth;
    clipBottom = client_.gl.canvasHeight;
    glDisable(GL_SCISSOR_TEST);
    GlFont::clearLineMask(client_);
}

void GlRaster::drawHorizontalLine(int x, int y, int length, int color) {
    if (client_.hudScaled()) fillRect(x, y, length, 1, color);
    else drawLines(client_, GL_LINES, color, 255, {x, y, x + length, y});
}

void GlRaster::drawVerticalLine(int x, int y, int length, int color) {
    if (client_.hudScaled()) fillRect(x, y, 1, length, color);
    else drawLines(client_, GL_LINES, color, 255, {x, y, x, y + length});
}

void GlRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    client_.gl.begin2DNoTexture();
    setColor(color);
    const float middle = client_.hudScaled() ? 0.5f : 0.3f;
    glBegin(GL_LINE_LOOP);
    place(client_, x1, y1, middle);
    place(client_, x2, y2, middle);
    glEnd();
}

void GlRaster::drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness) {
    if (x1 == x2 && y1 == y2) return;
    const ThickLine line(x1, y1, x2, y2, thickness);
    client_.gl.begin2DNoTexture();
    setColor(color);
    glBegin(GL_TRIANGLE_FAN);
    for (int i = 0; i < 4; i++) {
        const int corner = line.counterClockwise ? 3 - i : i;
        glVertex2f((float)line.x[corner], (float)(client_.gl.canvasHeight - line.y[corner]));
    }
    glEnd();
}

void GlRaster::drawRect(int x, int y, int width, int height, int color) { drawRectAlpha(x, y, width, height, color, 255); }

void GlRaster::drawRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    const int right = x + width - 1, bottom = y + height - 1;
    if (client_.hudScaled()) fillSides(client_, x, y, width, height, color, alpha);
    else drawLines(client_, GL_LINE_LOOP, color, alpha, {x, y, x, bottom, right, bottom, right, y});
}

void GlRaster::fillRect(int x, int y, int width, int height, int color) { fillRectAlpha(x, y, width, height, color, 255); }

void GlRaster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    client_.gl.begin2DNoTexture();
    setColor(color, alpha);
    glBegin(GL_TRIANGLE_FAN);
    place(client_, x, y, 0.0f);
    place(client_, x, y + height, 0.0f);
    place(client_, x + width, y + height, 0.0f);
    place(client_, x + width, y, 0.0f);
    glEnd();
}

void GlRaster::drawPixels(const Array<int>& pixels, int x, int y, int width, int height) {
    if (client_.hudScaled()) {
        drawPixelsScaled(client_, pixels, x, y, width, height);
        return;
    }
    client_.gl.begin2DNoTexture();
    glRasterPos2i(x, client_.gl.canvasHeight - y);
    glPixelZoom((float)client_.canvasScale, (float)(-client_.canvasScale));
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glDrawPixels(width, height, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
    glPixelZoom(1.0f, 1.0f);
    glEnable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
}

} // namespace rt4
