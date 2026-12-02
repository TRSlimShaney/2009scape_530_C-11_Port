// rt4/GlRaster.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlRaster.h"

#include "rt4/GameShell.h"
#include "rt4/GlFont.h"
#include "rt4/GlRenderer.h"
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

// client!dj.a (IIII)V
void GlRaster::drawHorizontalLine(jint x, jint y, jint length, jint color) {
    RT4_NOT_PORTED("GlRaster.drawHorizontalLine(int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float xCoordinateStart = (float) x + 0.3F;
        float xCoordinateEnd = xCoordinateStart + (float) length;
        float yCoordinate = (float) GlRenderer.canvasHeight - (float) y - 0.3F;
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_LINES);
        gl.glColor3ub((byte) (color >> 16), (byte) (color >> 8), (byte) color);
        gl.glVertex2f(xCoordinateStart, yCoordinate);
        gl.glVertex2f(xCoordinateEnd, yCoordinate);
        gl.glEnd();
    }
    */
}

// client!dj.b (IIII)V
void GlRaster::drawVerticalLine(jint x, jint y, jint height, jint color) {
    RT4_NOT_PORTED("GlRaster.drawVerticalLine(int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float xCoordinate = (float) x + 0.3F;
        float yCoordinateStart = (float) GlRenderer.canvasHeight - (float) y - 0.3F;
        float yCoordinateEnd = yCoordinateStart - (float) height;
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_LINES);
        gl.glColor3ub((byte) (color >> 16), (byte) (color >> 8), (byte) color);
        gl.glVertex2f(xCoordinate, yCoordinateStart);
        gl.glVertex2f(xCoordinate, yCoordinateEnd);
        gl.glEnd();
    }
    */
}

// client!dj.c ()V
void GlRaster::resetClipRegion() {
    RT4_NOT_PORTED("GlRaster.resetClipRegion()");
    /* Java:
    {
        clipLeft = 0;
        clipTop = 0;
        clipRight = GlRenderer.canvasWidth;
        clipBottom = GlRenderer.canvasHeight;
        GL2 gl = GlRenderer.gl;
        gl.glDisable(GL2.GL_SCISSOR_TEST);
        GlFont.clearLineMask();
    }
    */
}

// client!dj.a ([IIIII)V
void GlRaster::drawPixels(jvm::JArray<jint> pixels, jint x, jint y, jint width, jint height) {
    RT4_NOT_PORTED("GlRaster.drawPixels(int[], int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        GL2 gl = GlRenderer.gl;
        gl.glRasterPos2i(x, GlRenderer.canvasHeight - y);
        gl.glPixelZoom((float) GameShell.canvasScale, (float) -GameShell.canvasScale);
        gl.glDisable(GL2.GL_BLEND);
        gl.glDisable(GL2.GL_ALPHA_TEST);
        gl.glDrawPixels(width, height, GL2.GL_BGRA, GlRenderer.bigEndian ? GL2.GL_UNSIGNED_INT_8_8_8_8_REV : GL2.GL_UNSIGNED_BYTE, IntBuffer.wrap(pixels));
        gl.glPixelZoom(1.0F, 1.0F);
        gl.glEnable(GL2.GL_ALPHA_TEST);
        gl.glEnable(GL2.GL_BLEND);
    }
    */
}

// client!dj.a (IIIII)V
void GlRaster::drawRect(jint x, jint y, jint width, jint height, jint color) {
    RT4_NOT_PORTED("GlRaster.drawRect(int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float left = (float) x + 0.3F;
        float right = left + (float) (width - 1);
        float top = (float) GlRenderer.canvasHeight - (float) y - 0.3F;
        float bottom = top - (float) (height - 1);
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_LINE_LOOP);
        gl.glColor3ub((byte) (color >> 16), (byte) (color >> 8), (byte) color);
        gl.glVertex2f(left, top);
        gl.glVertex2f(left, bottom);
        gl.glVertex2f(right, bottom);
        gl.glVertex2f(right, top);
        gl.glEnd();
    }
    */
}

// client!dj.a (IIIIII)V
void GlRaster::drawRectAlpha(jint x, jint y, jint width, jint height, jint color, jint alpha) {
    RT4_NOT_PORTED("GlRaster.drawRectAlpha(int, int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float left = (float) x + 0.3F;
        float right = left + (float) (width - 1);
        float top = (float) GlRenderer.canvasHeight - (float) y - 0.3F;
        float bottom = top - (float) (height - 1);
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_LINE_LOOP);
        gl.glColor4ub((byte) (color >> 16), (byte) (color >> 8), (byte) color, alpha > 255 ? -1 : (byte) alpha);
        gl.glVertex2f(left, top);
        gl.glVertex2f(left, bottom);
        gl.glVertex2f(right, bottom);
        gl.glVertex2f(right, top);
        gl.glEnd();
    }
    */
}

// client!dj.b (IIIIII)V
void GlRaster::drawThickLine(jint x1, jint y1, jint x2, jint y2, jint color, jint lineWidth) {
    RT4_NOT_PORTED("GlRaster.drawThickLine(int, int, int, int, int, int)");
    /* Java:
    {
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
        int stepX = (dx << 16) / maxDist;
        int stepY = (dy << 16) / maxDist;
        if (stepY <= stepX) {
            stepX = -stepX;
        } else {
            stepY = -stepY;
        }
        int perpX1 = lineWidth * stepY >> 17;
        int perpX2 = lineWidth * stepY + 1 >> 17;
        int perpY1 = lineWidth * stepX >> 17;
        int perpY2 = lineWidth * stepX + 1 >> 17;
        int cornerAx = x1 + perpX1;
        int cornerBx = x1 - perpX2;
        int cornerCx = x1 + dx - perpX2;
        int cornerDx = x1 + dx + perpX1;
        int cornerAy = y1 + perpY1;
        int cornerBy = y1 - perpY2;
        int cornerCy = y1 + dy - perpY2;
        int cornerDy = y1 + dy + perpY1;
        GlRenderer.begin2DNoTexture();
        GL2 gl = GlRenderer.gl;
        gl.glColor3ub((byte) (color >> 16), (byte) (color >> 8), (byte) color);
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        if (stepY <= stepX) {
            gl.glVertex2f((float) cornerDx, (float) (GlRenderer.canvasHeight - cornerDy));
            gl.glVertex2f((float) cornerCx, (float) (GlRenderer.canvasHeight - cornerCy));
            gl.glVertex2f((float) cornerBx, (float) (GlRenderer.canvasHeight - cornerBy));
            gl.glVertex2f((float) cornerAx, (float) (GlRenderer.canvasHeight - cornerAy));
        } else {
            gl.glVertex2f((float) cornerAx, (float) (GlRenderer.canvasHeight - cornerAy));
            gl.glVertex2f((float) cornerBx, (float) (GlRenderer.canvasHeight - cornerBy));
            gl.glVertex2f((float) cornerCx, (float) (GlRenderer.canvasHeight - cornerCy));
            gl.glVertex2f((float) cornerDx, (float) (GlRenderer.canvasHeight - cornerDy));
        }
        gl.glEnd();
    }
    */
}

// client!dj.c (IIIIII)V
void GlRaster::fillRectAlpha(jint x, jint y, jint width, jint height, jint color, jint alpha) {
    RT4_NOT_PORTED("GlRaster.fillRectAlpha(int, int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float left = (float) x;
        float right = left + (float) width;
        float top = (float) (GlRenderer.canvasHeight - y);
        float bottom = top - (float) height;
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glColor4ub((byte) (color >> 16), (byte) (color >> 8), (byte) color, alpha > 255 ? -1 : (byte) alpha);
        gl.glVertex2f(left, top);
        gl.glVertex2f(left, bottom);
        gl.glVertex2f(right, bottom);
        gl.glVertex2f(right, top);
        gl.glEnd();
    }
    */
}

// client!dj.c (IIII)V
void GlRaster::setClipRegion(jint left, jint top, jint right, jint bottom) {
    RT4_NOT_PORTED("GlRaster.setClipRegion(int, int, int, int)");
    /* Java:
    {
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
        GL2 gl = GlRenderer.gl;
        gl.glEnable(GL2.GL_SCISSOR_TEST);
        if (clipLeft <= clipRight && clipTop <= clipBottom) {
            gl.glScissor((int) (clipLeft * GameShell.canvasScale + GameShell.subpixelX), (int) ((GlRenderer.canvasHeight - clipBottom) * GameShell.canvasScale + GameShell.subpixelY), (int) ((clipRight - clipLeft) * GameShell.canvasScale + GameShell.subpixelX), (int) ((clipBottom - clipTop) * GameShell.canvasScale + GameShell.subpixelY));
        } else {
            gl.glScissor(0, 0, 0, 0);
        }
        GlFont.clearLineMask();
    }
    */
}

// client!dj.d ()V
void GlRaster::clear() {
    RT4_NOT_PORTED("GlRaster.clear()");
    /* Java:
    {
        GlRenderer.gl.glClear(GL2.GL_DEPTH_BUFFER_BIT | GL2.GL_COLOR_BUFFER_BIT);
    }
    */
}

// client!dj.b (IIIII)V
void GlRaster::drawLine(jint x1, jint y1, jint x2, jint y2, jint color) {
    RT4_NOT_PORTED("GlRaster.drawLine(int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float glX1 = (float) x1 + 0.3F;
        float glX2 = (float) x2 + 0.3F;
        float glY1 = (float) GlRenderer.canvasHeight - (float) y1 - 0.3F;
        float glY2 = (float) GlRenderer.canvasHeight - (float) y2 - 0.3F;
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_LINE_LOOP);
        gl.glColor3ub((byte) (color >> 16), (byte) (color >> 8), (byte) color);
        gl.glVertex2f(glX1, glY1);
        gl.glVertex2f(glX2, glY2);
        gl.glEnd();
    }
    */
}

// client!dj.c (IIIII)V
void GlRaster::fillRect(jint x, jint y, jint width, jint height, jint color) {
    RT4_NOT_PORTED("GlRaster.fillRect(int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DNoTexture();
        float left = (float) x;
        float right = left + (float) width;
        float top = (float) (GlRenderer.canvasHeight - y);
        float bottom = top - (float) height;
        GL2 gl = GlRenderer.gl;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glColor3ub((byte) (color >> 16), (byte) (color >> 8), (byte) color);
        gl.glVertex2f(left, top);
        gl.glVertex2f(left, bottom);
        gl.glVertex2f(right, bottom);
        gl.glVertex2f(right, top);
        gl.glEnd();
    }
    */
}

// client!dj.d (IIII)V
void GlRaster::setClip(jint left, jint top, jint right, jint bottom) {
    RT4_NOT_PORTED("GlRaster.setClip(int, int, int, int)");
    /* Java:
    {
        if (left < 0) {
            left = 0;
        }
        if (top < 0) {
            top = 0;
        }
        if (right > GlRenderer.canvasWidth) {
            right = GlRenderer.canvasWidth;
        }
        if (bottom > GlRenderer.canvasHeight) {
            bottom = GlRenderer.canvasHeight;
        }
        clipLeft = left;
        clipTop = top;
        clipRight = right;
        clipBottom = bottom;
        GL2 gl = GlRenderer.gl;
        gl.glEnable(GL2.GL_SCISSOR_TEST);
        if (clipLeft <= clipRight && clipTop <= clipBottom) {
            gl.glScissor((int) (clipLeft * GameShell.canvasScale + GameShell.subpixelX), (int) ((GlRenderer.canvasHeight - clipBottom) * GameShell.canvasScale + GameShell.subpixelY), (int) ((clipRight - clipLeft) * GameShell.canvasScale + GameShell.subpixelX), (int) ((clipBottom - clipTop) * GameShell.canvasScale + GameShell.subpixelY));
        } else {
            gl.glScissor(0, 0, 0, 0);
        }
        GlFont.clearLineMask();
    }
    */
}


} // namespace rt4
