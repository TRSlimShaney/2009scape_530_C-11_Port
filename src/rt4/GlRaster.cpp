#include "rt4/GlRaster.h"

#include "rt4/GameShell.h"
#include "rt4/GlFont.h"
#include "rt4/GlRenderer.h"
#include "rt4/HudFilter.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int GlRaster::clipTop = 0;
int GlRaster::clipLeft = 0;
int GlRaster::clipRight = 0;
int GlRaster::clipBottom = 0;

GlRaster::GlRaster() {
}

GlRaster::~GlRaster() {
}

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

// Pixels (0xRRGGBB) through the HUD's filter.
void drawPixelsScaled(jvm::JArray<int> pixels, int x, int y, int width, int height) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<int> texture(1);
    gl->glGenTextures(1, texture, 0);
    GlRenderer::setTextureId(texture[0]);
    gl->glTexParameteri(3553, 10241, 9728);
    gl->glTexParameteri(3553, 10240, 9728);
    gl->glTexImage2D(3553, 0, 6407, width, height, 0, 32993, GlRenderer::bigEndian ? 33639 : 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_IntBuffer::wrap(pixels)));
    gl->glDisable(3042);
    gl->glDisable(3008);
    {
        const HudFilter filter(0, 0, width, height, 0);
        const float left = (float)x, right = left + (float)width, top = (float)(GlRenderer::canvasHeight - y), bottom = top - (float)height;
        gl->glBegin(6);
        gl->glTexCoord2f(1.0f, 0.0f);
        gl->glVertex2f(right, top);
        gl->glTexCoord2f(0.0f, 0.0f);
        gl->glVertex2f(left, top);
        gl->glTexCoord2f(0.0f, 1.0f);
        gl->glVertex2f(left, bottom);
        gl->glTexCoord2f(1.0f, 1.0f);
        gl->glVertex2f(right, bottom);
        gl->glEnd();
    }
    gl->glEnable(3008);
    gl->glEnable(3042);
    GlRenderer::setTextureId(-1);
    gl->glDeleteTextures(1, texture, 0);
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(1);
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glVertex2f(xCoordinateStart, yCoordinate);
    gl->glVertex2f(xCoordinateEnd, yCoordinate);
    gl->glEnd();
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(1);
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glVertex2f(xCoordinate, yCoordinateStart);
    gl->glVertex2f(xCoordinate, yCoordinateEnd);
    gl->glEnd();
}

void GlRaster::resetClipRegion() {
    clipLeft = 0;
    clipTop = 0;
    clipRight = GlRenderer::canvasWidth;
    clipBottom = GlRenderer::canvasHeight;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glDisable(3089);
    GlFont::clearLineMask();
}

void GlRaster::drawPixels(jvm::JArray<int> pixels, int x, int y, int width, int height) {
    if (GameShell::hudScaled()) {
        drawPixelsScaled(pixels, x, y, width, height);
        return;
    }
    GlRenderer::begin2DNoTexture();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glRasterPos2i(x, GlRenderer::canvasHeight - y);
    gl->glPixelZoom((float)GameShell::canvasScale, (float)(-GameShell::canvasScale));
    gl->glDisable(3042);
    gl->glDisable(3008);
    gl->glDrawPixels(width, height, 32993, GlRenderer::bigEndian ? 33639 : 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_IntBuffer::wrap(pixels)));
    gl->glPixelZoom(1.0f, 1.0f);
    gl->glEnable(3008);
    gl->glEnable(3042);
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(2);
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(2);
    gl->glColor4ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color, alpha > 255 ? (int8_t)-1 : (int8_t)alpha);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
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
    int stepX = jvm::idiv((dx << 16), maxDist);
    int stepY = jvm::idiv((dy << 16), maxDist);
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glBegin(6);
    if (stepY <= stepX) {
        gl->glVertex2f((float)cornerDx, (float)(GlRenderer::canvasHeight - cornerDy));
        gl->glVertex2f((float)cornerCx, (float)(GlRenderer::canvasHeight - cornerCy));
        gl->glVertex2f((float)cornerBx, (float)(GlRenderer::canvasHeight - cornerBy));
        gl->glVertex2f((float)cornerAx, (float)(GlRenderer::canvasHeight - cornerAy));
    } else {
        gl->glVertex2f((float)cornerAx, (float)(GlRenderer::canvasHeight - cornerAy));
        gl->glVertex2f((float)cornerBx, (float)(GlRenderer::canvasHeight - cornerBy));
        gl->glVertex2f((float)cornerCx, (float)(GlRenderer::canvasHeight - cornerCy));
        gl->glVertex2f((float)cornerDx, (float)(GlRenderer::canvasHeight - cornerDy));
    }
    gl->glEnd();
}

void GlRaster::fillRectAlpha(int x, int y, int width, int height, int color, int alpha) {
    GlRenderer::begin2DNoTexture();
    float left = (float)x;
    float right = left + (float)width;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)height;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(6);
    gl->glColor4ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color, alpha > 255 ? (int8_t)-1 : (int8_t)alpha);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glEnable(3089);
    if (clipLeft <= clipRight && GlRaster::clipTop <= clipBottom) {
        gl->glScissor(GameShell::windowX(clipLeft), GameShell::windowY(GlRenderer::canvasHeight - clipBottom), GameShell::windowWidth(clipLeft, clipRight - clipLeft), GameShell::windowHeight(GlRenderer::canvasHeight - clipBottom, clipBottom - clipTop));
    } else {
        gl->glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask();
}

void GlRaster::clear() {
    GlRenderer::gl->glClear(256 | 16384);
}

void GlRaster::drawLine(int x1, int y1, int x2, int y2, int color) {
    GlRenderer::begin2DNoTexture();
    const float middle = GameShell::hudScaled() ? 0.5f : 0.3f;
    float glX1 = (float)x1 + middle;
    float glX2 = (float)x2 + middle;
    float glY1 = (float)GlRenderer::canvasHeight - (float)y1 - middle;
    float glY2 = (float)GlRenderer::canvasHeight - (float)y2 - middle;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(2);
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glVertex2f(glX1, glY1);
    gl->glVertex2f(glX2, glY2);
    gl->glEnd();
}

void GlRaster::fillRect(int x, int y, int width, int height, int color) {
    GlRenderer::begin2DNoTexture();
    float left = (float)x;
    float right = left + (float)width;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)height;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(6);
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glEnable(3089);
    if (clipLeft <= clipRight && GlRaster::clipTop <= clipBottom) {
        gl->glScissor(GameShell::windowX(clipLeft), GameShell::windowY(GlRenderer::canvasHeight - clipBottom), GameShell::windowWidth(clipLeft, clipRight - clipLeft), GameShell::windowHeight(GlRenderer::canvasHeight - clipBottom, clipBottom - clipTop));
    } else {
        gl->glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask();
}

} // namespace rt4
