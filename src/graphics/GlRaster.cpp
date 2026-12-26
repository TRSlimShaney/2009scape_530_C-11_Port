#include "graphics/GlRaster.h"

#include "client/GameShell.h"
#include "graphics/GlFont.h"
#include "graphics/GlRenderer.h"
#include "graphics/HudFilter.h"
#include "platform/OpenGL.h"

namespace rt4 {

int GlRaster::clipTop = 0;
int GlRaster::clipLeft = 0;
int GlRaster::clipRight = 0;
int GlRaster::clipBottom = 0;

namespace {

// Not in Java: with the HUD enlarged, a rectangle's sides as filled ones. GL's lines are a whole number of
// the window's pixels wide, and to either side of their place.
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
void drawPixelsScaled(Array<int> pixels, int x, int y, int width, int height) {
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

void GlRaster::drawHorizontalLine(int x, int y, int length, int color) {
    if (GameShell::hudScaled()) {
        fillRect(x, y, length, 1, color);
        return;
    }
    GlRenderer::begin2DNoTexture();
    float xCoordinateStart = (float)x + 0.3f;
    float xCoordinateEnd = xCoordinateStart + (float)length;
    float yCoordinate = (float)GlRenderer::canvasHeight - (float)y - 0.3f;
    glBegin(GL_LINES);
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glVertex2f(xCoordinateStart, yCoordinate);
    glVertex2f(xCoordinateEnd, yCoordinate);
    glEnd();
}

void GlRaster::drawVerticalLine(int x, int y, int height, int color) {
    if (GameShell::hudScaled()) {
        fillRect(x, y, 1, height, color);
        return;
    }
    GlRenderer::begin2DNoTexture();
    float xCoordinate = (float)x + 0.3f;
    float yCoordinateStart = (float)GlRenderer::canvasHeight - (float)y - 0.3f;
    float yCoordinateEnd = yCoordinateStart - (float)height;
    glBegin(GL_LINES);
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glVertex2f(xCoordinate, yCoordinateStart);
    glVertex2f(xCoordinate, yCoordinateEnd);
    glEnd();
}

void GlRaster::resetClipRegion() {
    clipLeft = 0;
    clipTop = 0;
    clipRight = GlRenderer::canvasWidth;
    clipBottom = GlRenderer::canvasHeight;
    glDisable(GL_SCISSOR_TEST);
    GlFont::clearLineMask();
}

void GlRaster::drawPixels(Array<int> pixels, int x, int y, int width, int height) {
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

void GlRaster::drawRect(int x, int y, int width, int height, int color) {
    if (GameShell::hudScaled()) {
        fillSides(x, y, width, height, color, 255);
        return;
    }
    GlRenderer::begin2DNoTexture();
    float left = (float)x + 0.3f;
    float right = left + (float)(width - 1);
    float top = (float)GlRenderer::canvasHeight - (float)y - 0.3f;
    float bottom = top - (float)(height - 1);
    glBegin(GL_LINE_LOOP);
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glVertex2f(left, top);
    glVertex2f(left, bottom);
    glVertex2f(right, bottom);
    glVertex2f(right, top);
    glEnd();
}

void GlRaster::drawRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    if (GameShell::hudScaled()) {
        fillSides(x, y, width, height, color, alpha);
        return;
    }
    GlRenderer::begin2DNoTexture();
    float left = (float)x + 0.3f;
    float right = left + (float)(width - 1);
    float top = (float)GlRenderer::canvasHeight - (float)y - 0.3f;
    float bottom = top - (float)(height - 1);
    glBegin(GL_LINE_LOOP);
    glColor4ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color, alpha > 255 ? (int8_t)-1 : (int8_t)alpha);
    glVertex2f(left, top);
    glVertex2f(left, bottom);
    glVertex2f(right, bottom);
    glVertex2f(right, top);
    glEnd();
}

void GlRaster::drawThickLine(int x1, int y1, int x2, int y2, int color, int lineWidth) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    int absDx = dx >= 0 ? dx : -dx;
    int absDy = dy >= 0 ? dy : -dy;
    int maxDist = absDx;
    if (absDx < absDy) {
        maxDist = absDy;
    }
    if (maxDist == 0) {
        return;
    }
    int stepX = divide(dx << 16, maxDist);
    int stepY = divide(dy << 16, maxDist);
    if (stepY <= stepX) {
        stepX = -stepX;
    } else {
        stepY = -stepY;
    }
    int perpX1 = (lineWidth * stepY) >> 17;
    int perpX2 = (lineWidth * stepY + 1) >> 17;
    int perpY1 = (lineWidth * stepX) >> 17;
    int perpY2 = (lineWidth * stepX + 1) >> 17;
    int cornerAx = x1 + perpX1;
    int cornerBx = x1 - perpX2;
    int cornerCx = x1 + dx - perpX2;
    int cornerDx = x1 + dx + perpX1;
    int cornerAy = y1 + perpY1;
    int cornerBy = y1 - perpY2;
    int cornerCy = y1 + dy - perpY2;
    int cornerDy = y1 + dy + perpY1;
    GlRenderer::begin2DNoTexture();
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glBegin(GL_TRIANGLE_FAN);
    if (stepY <= stepX) {
        glVertex2f((float)cornerDx, (float)(GlRenderer::canvasHeight - cornerDy));
        glVertex2f((float)cornerCx, (float)(GlRenderer::canvasHeight - cornerCy));
        glVertex2f((float)cornerBx, (float)(GlRenderer::canvasHeight - cornerBy));
        glVertex2f((float)cornerAx, (float)(GlRenderer::canvasHeight - cornerAy));
    } else {
        glVertex2f((float)cornerAx, (float)(GlRenderer::canvasHeight - cornerAy));
        glVertex2f((float)cornerBx, (float)(GlRenderer::canvasHeight - cornerBy));
        glVertex2f((float)cornerCx, (float)(GlRenderer::canvasHeight - cornerCy));
        glVertex2f((float)cornerDx, (float)(GlRenderer::canvasHeight - cornerDy));
    }
    glEnd();
}

void GlRaster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    GlRenderer::begin2DNoTexture();
    float left = (float)x;
    float right = left + (float)width;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)height;
    glBegin(GL_TRIANGLE_FAN);
    glColor4ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color, alpha > 255 ? (int8_t)-1 : (int8_t)alpha);
    glVertex2f(left, top);
    glVertex2f(left, bottom);
    glVertex2f(right, bottom);
    glVertex2f(right, top);
    glEnd();
}

void GlRaster::setClipRegion(int left, int top, int right, int bottom) {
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
    applyClip();
}

void GlRaster::clear() {
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
}

void GlRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    GlRenderer::begin2DNoTexture();
    const float middle = GameShell::hudScaled() ? 0.5f : 0.3f;
    float glX1 = (float)x1 + middle;
    float glX2 = (float)x2 + middle;
    float glY1 = (float)GlRenderer::canvasHeight - (float)y1 - middle;
    float glY2 = (float)GlRenderer::canvasHeight - (float)y2 - middle;
    glBegin(GL_LINE_LOOP);
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glVertex2f(glX1, glY1);
    glVertex2f(glX2, glY2);
    glEnd();
}

void GlRaster::fillRect(int x, int y, int width, int height, int color) {
    GlRenderer::begin2DNoTexture();
    float left = (float)x;
    float right = left + (float)width;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)height;
    glBegin(GL_TRIANGLE_FAN);
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glVertex2f(left, top);
    glVertex2f(left, bottom);
    glVertex2f(right, bottom);
    glVertex2f(right, top);
    glEnd();
}

void GlRaster::setClip(int left, int top, int right, int bottom) {
    if (left < 0) {
        left = 0;
    }
    if (top < 0) {
        top = 0;
    }
    if (right > GlRenderer::canvasWidth) {
        right = GlRenderer::canvasWidth;
    }
    if (bottom > GlRenderer::canvasHeight) {
        bottom = GlRenderer::canvasHeight;
    }
    clipLeft = left;
    clipTop = top;
    clipRight = right;
    clipBottom = bottom;
    applyClip();
}

} // namespace rt4
