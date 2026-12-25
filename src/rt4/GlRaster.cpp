// rt4/GlRaster.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- GlRaster --------------------------------------------------------------

jint GlRaster::clipTop = 0;
jint GlRaster::clipLeft = 0;
jint GlRaster::clipRight = 0;
jint GlRaster::clipBottom = 0;

GlRaster::GlRaster() {
}

GlRaster::~GlRaster() {
}

namespace {

// Not in Java: with the HUD enlarged, a rectangle's sides as filled ones. GL's lines are a whole number of
// the window's pixels wide, and to either side of their place.
void fillSides(jint x, jint y, jint width, jint height, jint color, jint alpha) {
    if (width <= 0 || height <= 0) return;
    GlRaster::fillRectAlpha(x, y, width, 1, color, alpha);
    if (height > 1) GlRaster::fillRectAlpha(x, y + height - 1, width, 1, color, alpha);
    if (height <= 2) return;
    GlRaster::fillRectAlpha(x, y + 1, 1, height - 2, color, alpha);
    if (width > 1) GlRaster::fillRectAlpha(x + width - 1, y + 1, 1, height - 2, color, alpha);
}

// Pixels (0xRRGGBB) through the HUD's filter.
void drawPixelsScaled(jvm::JArray<jint> pixels, jint x, jint y, jint width, jint height) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<jint> texture(1);
    gl->glGenTextures(1, texture, 0);
    GlRenderer::setTextureId(texture[0]);
    gl->glTexParameteri(3553, 10241, 9728);
    gl->glTexParameteri(3553, 10240, 9728);
    gl->glTexImage2D(3553, 0, 6407, width, height, 0, 32993, GlRenderer::bigEndian ? 33639 : 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_IntBuffer::wrap(pixels)));
    gl->glDisable(3042);
    gl->glDisable(3008);
    {
        const HudFilter filter(0, 0, width, height, 0);
        const jfloat left = (jfloat)x, right = left + (jfloat)width, top = (jfloat)(GlRenderer::canvasHeight - y), bottom = top - (jfloat)height;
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

// client!dj.a (IIII)V
void GlRaster::drawHorizontalLine(jint x, jint y, jint length, jint color) {
    if (GameShell::hudScaled()) {
        GlRaster::fillRect(x, y, length, 1, color);
        return;
    }
    GlRenderer::begin2DNoTexture();
    jfloat xCoordinateStart = (jfloat)x + 0.3f;
    jfloat xCoordinateEnd = xCoordinateStart + (jfloat)length;
    jfloat yCoordinate = (jfloat)GlRenderer::canvasHeight - (jfloat)y - 0.3f;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(1);
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glVertex2f(xCoordinateStart, yCoordinate);
    gl->glVertex2f(xCoordinateEnd, yCoordinate);
    gl->glEnd();
}

// client!dj.b (IIII)V
void GlRaster::drawVerticalLine(jint x, jint y, jint height, jint color) {
    if (GameShell::hudScaled()) {
        GlRaster::fillRect(x, y, 1, height, color);
        return;
    }
    GlRenderer::begin2DNoTexture();
    jfloat xCoordinate = (jfloat)x + 0.3f;
    jfloat yCoordinateStart = (jfloat)GlRenderer::canvasHeight - (jfloat)y - 0.3f;
    jfloat yCoordinateEnd = yCoordinateStart - (jfloat)height;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(1);
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glVertex2f(xCoordinate, yCoordinateStart);
    gl->glVertex2f(xCoordinate, yCoordinateEnd);
    gl->glEnd();
}

// client!dj.c ()V
void GlRaster::resetClipRegion() {
    GlRaster::clipLeft = 0;
    GlRaster::clipTop = 0;
    GlRaster::clipRight = GlRenderer::canvasWidth;
    GlRaster::clipBottom = GlRenderer::canvasHeight;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glDisable(3089);
    GlFont::clearLineMask();
}

// client!dj.a ([IIIII)V
void GlRaster::drawPixels(jvm::JArray<jint> pixels, jint x, jint y, jint width, jint height) {
    if (GameShell::hudScaled()) {
        drawPixelsScaled(pixels, x, y, width, height);
        return;
    }
    GlRenderer::begin2DNoTexture();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glRasterPos2i(x, GlRenderer::canvasHeight - y);
    gl->glPixelZoom((jfloat)GameShell::canvasScale, (jfloat)(-GameShell::canvasScale));
    gl->glDisable(3042);
    gl->glDisable(3008);
    gl->glDrawPixels(width, height, 32993, GlRenderer::bigEndian ? 33639 : 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_IntBuffer::wrap(pixels)));
    gl->glPixelZoom(1.0f, 1.0f);
    gl->glEnable(3008);
    gl->glEnable(3042);
}

// client!dj.a (IIIII)V
void GlRaster::drawRect(jint x, jint y, jint width, jint height, jint color) {
    if (GameShell::hudScaled()) {
        fillSides(x, y, width, height, color, 255);
        return;
    }
    GlRenderer::begin2DNoTexture();
    jfloat left = (jfloat)x + 0.3f;
    jfloat right = left + (jfloat)(width - 1);
    jfloat top = (jfloat)GlRenderer::canvasHeight - (jfloat)y - 0.3f;
    jfloat bottom = top - (jfloat)(height - 1);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(2);
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
}

// client!dj.a (IIIIII)V
void GlRaster::drawRectAlpha(jint x, jint y, jint width, jint height, jint color, jint alpha) {
    if (GameShell::hudScaled()) {
        fillSides(x, y, width, height, color, alpha);
        return;
    }
    GlRenderer::begin2DNoTexture();
    jfloat left = (jfloat)x + 0.3f;
    jfloat right = left + (jfloat)(width - 1);
    jfloat top = (jfloat)GlRenderer::canvasHeight - (jfloat)y - 0.3f;
    jfloat bottom = top - (jfloat)(height - 1);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(2);
    gl->glColor4ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color, alpha > 255 ? (jbyte)-1 : (jbyte)alpha);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
}

// client!dj.b (IIIIII)V
void GlRaster::drawThickLine(jint x1, jint y1, jint x2, jint y2, jint color, jint lineWidth) {
    jint dx = x2 - x1;
    jint dy = y2 - y1;
    jint absDx = dx >= 0 ? dx : -dx;
    jint absDy = dy >= 0 ? dy : -dy;
    jint maxDist = absDx;
    if (absDx < absDy) {
        maxDist = absDy;
    }
    if (maxDist == 0) {
        return;
    }
    jint stepX = jvm::idiv((dx << 16), maxDist);
    jint stepY = jvm::idiv((dy << 16), maxDist);
    if (stepY <= stepX) {
        stepX = -stepX;
    } else {
        stepY = -stepY;
    }
    jint perpX1 = (lineWidth * stepY) >> 17;
    jint perpX2 = (lineWidth * stepY + 1) >> 17;
    jint perpY1 = (lineWidth * stepX) >> 17;
    jint perpY2 = (lineWidth * stepX + 1) >> 17;
    jint cornerAx = x1 + perpX1;
    jint cornerBx = x1 - perpX2;
    jint cornerCx = x1 + dx - perpX2;
    jint cornerDx = x1 + dx + perpX1;
    jint cornerAy = y1 + perpY1;
    jint cornerBy = y1 - perpY2;
    jint cornerCy = y1 + dy - perpY2;
    jint cornerDy = y1 + dy + perpY1;
    GlRenderer::begin2DNoTexture();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glBegin(6);
    if (stepY <= stepX) {
        gl->glVertex2f((jfloat)cornerDx, (jfloat)(GlRenderer::canvasHeight - cornerDy));
        gl->glVertex2f((jfloat)cornerCx, (jfloat)(GlRenderer::canvasHeight - cornerCy));
        gl->glVertex2f((jfloat)cornerBx, (jfloat)(GlRenderer::canvasHeight - cornerBy));
        gl->glVertex2f((jfloat)cornerAx, (jfloat)(GlRenderer::canvasHeight - cornerAy));
    } else {
        gl->glVertex2f((jfloat)cornerAx, (jfloat)(GlRenderer::canvasHeight - cornerAy));
        gl->glVertex2f((jfloat)cornerBx, (jfloat)(GlRenderer::canvasHeight - cornerBy));
        gl->glVertex2f((jfloat)cornerCx, (jfloat)(GlRenderer::canvasHeight - cornerCy));
        gl->glVertex2f((jfloat)cornerDx, (jfloat)(GlRenderer::canvasHeight - cornerDy));
    }
    gl->glEnd();
}

// client!dj.c (IIIIII)V
void GlRaster::fillRectAlpha(jint x, jint y, jint width, jint height, jint color, jint alpha) {
    GlRenderer::begin2DNoTexture();
    jfloat left = (jfloat)x;
    jfloat right = left + (jfloat)width;
    jfloat top = (jfloat)(GlRenderer::canvasHeight - y);
    jfloat bottom = top - (jfloat)height;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(6);
    gl->glColor4ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color, alpha > 255 ? (jbyte)-1 : (jbyte)alpha);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
}

// client!dj.c (IIII)V
void GlRaster::setClipRegion(jint left, jint top, jint right, jint bottom) {
    if (GlRaster::clipLeft < left) {
        GlRaster::clipLeft = left;
    }
    if (GlRaster::clipTop < top) {
        GlRaster::clipTop = top;
    }
    if (GlRaster::clipRight > right) {
        GlRaster::clipRight = right;
    }
    if (GlRaster::clipBottom > bottom) {
        GlRaster::clipBottom = bottom;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glEnable(3089);
    if (GlRaster::clipLeft <= GlRaster::clipRight && GlRaster::clipTop <= GlRaster::clipBottom) {
        gl->glScissor(GameShell::windowX(GlRaster::clipLeft), GameShell::windowY(GlRenderer::canvasHeight - GlRaster::clipBottom), GameShell::windowWidth(GlRaster::clipLeft, GlRaster::clipRight - GlRaster::clipLeft), GameShell::windowHeight(GlRenderer::canvasHeight - GlRaster::clipBottom, GlRaster::clipBottom - GlRaster::clipTop));
    } else {
        gl->glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask();
}

// client!dj.d ()V
void GlRaster::clear() {
    GlRenderer::gl->glClear(256 | 16384);
}

// client!dj.b (IIIII)V
void GlRaster::drawLine(jint x1, jint y1, jint x2, jint y2, jint color) {
    GlRenderer::begin2DNoTexture();
    const jfloat middle = GameShell::hudScaled() ? 0.5f : 0.3f;
    jfloat glX1 = (jfloat)x1 + middle;
    jfloat glX2 = (jfloat)x2 + middle;
    jfloat glY1 = (jfloat)GlRenderer::canvasHeight - (jfloat)y1 - middle;
    jfloat glY2 = (jfloat)GlRenderer::canvasHeight - (jfloat)y2 - middle;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(2);
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glVertex2f(glX1, glY1);
    gl->glVertex2f(glX2, glY2);
    gl->glEnd();
}

// client!dj.c (IIIII)V
void GlRaster::fillRect(jint x, jint y, jint width, jint height, jint color) {
    GlRenderer::begin2DNoTexture();
    jfloat left = (jfloat)x;
    jfloat right = left + (jfloat)width;
    jfloat top = (jfloat)(GlRenderer::canvasHeight - y);
    jfloat bottom = top - (jfloat)height;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBegin(6);
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glVertex2f(left, top);
    gl->glVertex2f(left, bottom);
    gl->glVertex2f(right, bottom);
    gl->glVertex2f(right, top);
    gl->glEnd();
}

// client!dj.d (IIII)V
void GlRaster::setClip(jint left, jint top, jint right, jint bottom) {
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
    GlRaster::clipLeft = left;
    GlRaster::clipTop = top;
    GlRaster::clipRight = right;
    GlRaster::clipBottom = bottom;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glEnable(3089);
    if (GlRaster::clipLeft <= GlRaster::clipRight && GlRaster::clipTop <= GlRaster::clipBottom) {
        gl->glScissor(GameShell::windowX(GlRaster::clipLeft), GameShell::windowY(GlRenderer::canvasHeight - GlRaster::clipBottom), GameShell::windowWidth(GlRaster::clipLeft, GlRaster::clipRight - GlRaster::clipLeft), GameShell::windowHeight(GlRenderer::canvasHeight - GlRaster::clipBottom, GlRaster::clipBottom - GlRaster::clipTop));
    } else {
        gl->glScissor(0, 0, 0, 0);
    }
    GlFont::clearLineMask();
}


} // namespace rt4
