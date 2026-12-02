// rt4/GlSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlSprite.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/IntUtils.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlSprite --------------------------------------------------------------

// client!cf.<init> (IIIIII[I)V
GlSprite::GlSprite(jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
    this->uploadPixels(pixels);
    this->compileDisplayList();
}

// client!cf.<init> (Lclient!mm;)V
GlSprite::GlSprite(jvm::Ref<SoftwareSprite> src) {
    this->innerWidth = src->innerWidth;
    this->innerHeight = src->innerHeight;
    this->xOffset = src->xOffset;
    this->yOffset = src->yOffset;
    this->width = src->width;
    this->height = src->height;
    this->pixels = src->pixels;
    this->uploadPixels(src->pixels);
    this->compileDisplayList();
}

GlSprite::~GlSprite() {
}

// client!cf.d (I)V
void GlSprite::setTextureFilter(jint mode) {
    RT4_NOT_PORTED("GlSprite.setTextureFilter(int)");
    /* Java:
    {
        if (this.filterMode == mode) {
            return;
        }
        this.filterMode = mode;
        GL2 gl = GlRenderer.gl;
        if (mode == 2) {
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
        } else {
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_NEAREST);
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_NEAREST);
        }
    }
    */
}

// client!cf.a (IILclient!cf;)V
void GlSprite::renderClipped(jint x, jint y, jvm::Ref<GlSprite> clipMask) {
    RT4_NOT_PORTED("GlSprite.renderClipped(int, int, GlSprite)");
    /* Java:
    {
        if (clipMask == null) {
            return;
        }
        GlRenderer.begin2DReplace();
        GlRenderer.setTextureId(clipMask.textureId);
        clipMask.setTextureFilter(1);
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        gl.glEnable(GL2.GL_TEXTURE_2D);
        gl.glBindTexture(GL2.GL_TEXTURE_2D, clipMask.textureId);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_REPLACE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_PREVIOUS);
        float clipU0 = (float) (x - GlRaster.clipLeft) / (float) clipMask.powerOfTwoWidth;
        float clipV0 = (float) (y - GlRaster.clipTop) / (float) clipMask.powerOfTwoHeight;
        float clipU1 = (float) (x + this.width - GlRaster.clipLeft) / (float) clipMask.powerOfTwoWidth;
        float clipV1 = (float) (y + this.height - GlRaster.clipTop) / (float) clipMask.powerOfTwoHeight;
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glColor4f(1.0F, 1.0F, 1.0F, 1.0F);
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, clipU1, clipV0);
        gl.glTexCoord2f(texU, 0.0F);
        gl.glVertex2f((float) (drawX + this.width), (float) (GlRenderer.canvasHeight - drawY));
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, clipU0, clipV0);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f((float) drawX, (float) (GlRenderer.canvasHeight - drawY));
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, clipU0, clipV1);
        gl.glTexCoord2f(0.0F, texV);
        gl.glVertex2f((float) drawX, (float) (GlRenderer.canvasHeight - drawY - this.height));
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, clipU1, clipV1);
        gl.glTexCoord2f(texU, texV);
        gl.glVertex2f((float) (drawX + this.width), (float) (GlRenderer.canvasHeight - drawY - this.height));
        gl.glEnd();
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_TEXTURE);
        gl.glDisable(GL2.GL_TEXTURE_2D);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
    }
    */
}

// client!cf.c (IIIII)V
void GlSprite::renderTiledAlpha(jint x, jint y, jint alpha, jint tilesX, jint tilesY) {
    RT4_NOT_PORTED("GlSprite.renderTiledAlpha(int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DModulateAlt();
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        float totalU = texU * (float) tilesX;
        float totalV = texV * (float) tilesY;
        int left = x + this.xOffset;
        int right = left + this.width * tilesX;
        int top = GlRenderer.canvasHeight - y - this.yOffset;
        int bottom = top - this.height * tilesY;
        float alphaF = (float) alpha / 256.0F;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glColor4f(1.0F, 1.0F, 1.0F, alphaF);
        gl.glTexCoord2f(totalU, 0.0F);
        gl.glVertex2f((float) right, (float) top);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f((float) left, (float) top);
        gl.glTexCoord2f(0.0F, totalV);
        gl.glVertex2f((float) left, (float) bottom);
        gl.glTexCoord2f(totalU, totalV);
        gl.glVertex2f((float) right, (float) bottom);
        gl.glEnd();
    }
    */
}

// client!cf.a (IIIIIIIILclient!cf;)V
void GlSprite::renderRotatedTransparent(jint x, jint y, jint destWidth, jint destHeight, jint srcX, jint srcY, jint angle, jint zoom, jvm::Ref<GlSprite> clipMask) {
    RT4_NOT_PORTED("GlSprite.renderRotatedTransparent(int, int, int, int, int, int, int, int, GlSprite)");
    /* Java:
    {
        if (clipMask == null) {
            return;
        }
        GlRenderer.begin2DReplace();
        GlRenderer.setTextureId(clipMask.textureId);
        clipMask.setTextureFilter(1);
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        if (GlobalConfig.BILINEAR_MINIMAP) {
            this.setTextureFilter(2);
        } else {
            this.setTextureFilter(1);
        }
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        gl.glEnable(GL2.GL_TEXTURE_2D);
        gl.glBindTexture(GL2.GL_TEXTURE_2D, clipMask.textureId);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_REPLACE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_PREVIOUS);
        int halfW = -destWidth / 2;
        int halfH = -destHeight / 2;
        int halfWPos = -halfW;
        int halfHPos = -halfH;
        int sinAngle = (int) (Math.sin((double) angle / 326.11D) * 65536.0D);
        int cosAngle = (int) (Math.cos((double) angle / 326.11D) * 65536.0D);
        int scaledSin = sinAngle * zoom >> 8;
        int scaledCos = cosAngle * zoom >> 8;
        int tlX = (srcX << 16) + halfH * scaledSin + halfW * scaledCos;
        int tlY = (srcY << 16) + (halfH * scaledCos - halfW * scaledSin);
        int trX = (srcX << 16) + halfH * scaledSin + halfWPos * scaledCos;
        int trY = (srcY << 16) + (halfH * scaledCos - halfWPos * scaledSin);
        int blX = (srcX << 16) + halfHPos * scaledSin + halfW * scaledCos;
        int blY = (srcY << 16) + (halfHPos * scaledCos - halfW * scaledSin);
        int brX = (srcX << 16) + halfHPos * scaledSin + halfWPos * scaledCos;
        int brY = (srcY << 16) + (halfHPos * scaledCos - halfWPos * scaledSin);
        float maskU = (float) clipMask.width / (float) clipMask.powerOfTwoWidth;
        float maskV = (float) clipMask.height / (float) clipMask.powerOfTwoHeight;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glColor4f(1.0F, 1.0F, 1.0F, 1.0F);
        float texWidthF = (float) this.powerOfTwoWidth * 65536.0F;
        float texHeightF = (float) (this.powerOfTwoHeight * 65536);
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, maskU, 0.0F);
        gl.glTexCoord2f((float) trX / texWidthF, (float) trY / texHeightF);
        gl.glVertex2f((float) (x + destWidth), (float) (GlRenderer.canvasHeight - y));
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, 0.0F, 0.0F);
        gl.glTexCoord2f((float) tlX / texWidthF, (float) tlY / texHeightF);
        gl.glVertex2f((float) x, (float) (GlRenderer.canvasHeight - y));
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, 0.0F, maskV);
        gl.glTexCoord2f((float) blX / texWidthF, (float) blY / texHeightF);
        gl.glVertex2f((float) x, (float) (GlRenderer.canvasHeight - y - destHeight));
        gl.glMultiTexCoord2f(GL2.GL_TEXTURE1, maskU, maskV);
        gl.glTexCoord2f((float) brX / texWidthF, (float) brY / texHeightF);
        gl.glVertex2f((float) (x + destWidth), (float) (GlRenderer.canvasHeight - y - destHeight));
        gl.glEnd();
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_TEXTURE);
        gl.glDisable(GL2.GL_TEXTURE_2D);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
    }
    */
}

// client!cf.d (II)V
void GlSprite::renderHorizontalFlip(jint x, jint y) {
    RT4_NOT_PORTED("GlSprite.renderHorizontalFlip(int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        gl.glTranslatef((float) drawX, (float) (GlRenderer.canvasHeight - drawY), 0.0F);
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f((float) this.width, 0.0F);
        gl.glTexCoord2f(texU, 0.0F);
        gl.glVertex2f(0.0F, 0.0F);
        gl.glTexCoord2f(texU, texV);
        gl.glVertex2f(0.0F, (float) -this.height);
        gl.glTexCoord2f(0.0F, texV);
        gl.glVertex2f((float) this.width, (float) -this.height);
        gl.glEnd();
        gl.glLoadIdentity();
    }
    */
}

// client!cf.e (II)V
void GlSprite::render(jint x, jint y) {
    RT4_NOT_PORTED("GlSprite.render(int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        gl.glTranslatef((float) drawX, (float) (GlRenderer.canvasHeight - drawY), 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!cf.b (IIIIII)V
void GlSprite::renderRotatedFixed(jint centerX, jint centerY, jint angle) {
    RT4_NOT_PORTED("GlSprite.renderRotatedFixed(int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(2);
        int originX = 240 - (this.xOffset << 4);
        int originY = 240 - (this.yOffset << 4);
        gl.glTranslatef((float) centerX / 16.0F, (float) GlRenderer.canvasHeight - (float) centerY / 16.0F, 0.0F);
        gl.glRotatef((float) -angle * 0.005493164F, 0.0F, 0.0F, 1.0F);
        gl.glTranslatef((float) -originX / 16.0F, (float) originY / 16.0F, 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!cf.a (IIII)V
void GlSprite::renderResized(jint x, jint y, jint destWidth, jint destHeight) {
    RT4_NOT_PORTED("GlSprite.renderResized(int, int, int, int)");
    /* Java:
    {
        if (destWidth <= 0 || destHeight <= 0) {
            return;
        }
        GlRenderer.begin2DReplace();
        int srcWidth = this.width;
        int srcHeight = this.height;
        int srcOffX = 0;
        int srcOffY = 0;
        int totalWidth = this.innerWidth;
        int totalHeight = this.innerHeight;
        int scaleX = (totalWidth << 16) / destWidth;
        int scaleY = (totalHeight << 16) / destHeight;
        int adj;
        if (this.xOffset > 0) {
            adj = ((this.xOffset << 16) + scaleX - 1) / scaleX;
            x += adj;
            srcOffX = adj * scaleX - (this.xOffset << 16);
        }
        if (this.yOffset > 0) {
            adj = ((this.yOffset << 16) + scaleY - 1) / scaleY;
            y += adj;
            srcOffY = adj * scaleY - (this.yOffset << 16);
        }
        if (srcWidth < totalWidth) {
            destWidth = ((srcWidth << 16) + scaleX - srcOffX - 1) / scaleX;
        }
        if (srcHeight < totalHeight) {
            destHeight = ((srcHeight << 16) + scaleY - srcOffY - 1) / scaleY;
        }
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(2);
        float left = (float) x;
        float right = left + (float) destWidth;
        float top = (float) (GlRenderer.canvasHeight - y);
        float bottom = top - (float) destHeight;
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glTexCoord2f(texU, 0.0F);
        gl.glVertex2f(right, top);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f(left, top);
        gl.glTexCoord2f(0.0F, texV);
        gl.glVertex2f(left, bottom);
        gl.glTexCoord2f(texU, texV);
        gl.glVertex2f(right, bottom);
        gl.glEnd();
    }
    */
}

// client!cf.c (II)V
void GlSprite::drawPixels(jint x, jint y) {
    RT4_NOT_PORTED("GlSprite.drawPixels(int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        gl.glTranslatef((float) drawX, (float) (GlRenderer.canvasHeight - drawY), 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!cf.finalize ()V
void GlSprite::finalize() {
    RT4_NOT_PORTED("GlSprite.finalize()");
    /* Java:
    {
        if (this.textureId != -1) {
            GlCleaner.deleteTexture2d(this.textureId, this.textureDataSize, this.contextId);
            this.textureId = -1;
            this.textureDataSize = 0;
        }
        if (this.displayListId != -1) {
            GlCleaner.deleteList(this.displayListId, this.contextId);
            this.displayListId = -1;
        }
        super.finalize();
    }
    */
}

// client!cf.a (IIIIII)V
void GlSprite::drawRotatedScaled(jint pivotX, jint pivotY, jint centerX, jint centerY, jint angle, jint scale) {
    RT4_NOT_PORTED("GlSprite.drawRotatedScaled(int, int, int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        int originX = pivotX - (this.xOffset << 4);
        int originY = pivotY - (this.yOffset << 4);
        gl.glTranslatef((float) centerX / 16.0F, (float) GlRenderer.canvasHeight - (float) centerY / 16.0F, 0.0F);
        gl.glRotatef((float) angle * 0.005493164F, 0.0F, 0.0F, 1.0F);
        if (scale != 4096) {
            gl.glScalef((float) scale / 4096.0F, (float) scale / 4096.0F, 0.0F);
        }
        gl.glTranslatef((float) -originX / 16.0F, (float) originY / 16.0F, 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!cf.b (IIIII)V
void GlSprite::renderAlpha(jint x, jint y, jint destWidth, jint destHeight, jint alpha) {
    RT4_NOT_PORTED("GlSprite.renderAlpha(int, int, int, int, int)");
    /* Java:
    {
        if (destWidth <= 0 || destHeight <= 0) {
            return;
        }
        GlRenderer.begin2DModulateAlt();
        int srcWidth = this.width;
        int srcHeight = this.height;
        int srcOffX = 0;
        int srcOffY = 0;
        int totalWidth = this.innerWidth;
        int totalHeight = this.innerHeight;
        int scaleX = (totalWidth << 16) / destWidth;
        int scaleY = (totalHeight << 16) / destHeight;
        int adj;
        if (this.xOffset > 0) {
            adj = ((this.xOffset << 16) + scaleX - 1) / scaleX;
            x += adj;
            srcOffX = adj * scaleX - (this.xOffset << 16);
        }
        if (this.yOffset > 0) {
            adj = ((this.yOffset << 16) + scaleY - 1) / scaleY;
            y += adj;
            srcOffY = adj * scaleY - (this.yOffset << 16);
        }
        if (srcWidth < totalWidth) {
            destWidth = ((srcWidth << 16) + scaleX - srcOffX - 1) / scaleX;
        }
        if (srcHeight < totalHeight) {
            destHeight = ((srcHeight << 16) + scaleY - srcOffY - 1) / scaleY;
        }
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        float left = (float) x;
        float right = left + (float) destWidth;
        float top = (float) (GlRenderer.canvasHeight - y);
        float bottom = top - (float) destHeight;
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        float alphaF = (float) alpha / 256.0F;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glColor4f(1.0F, 1.0F, 1.0F, alphaF);
        gl.glTexCoord2f(texU, 0.0F);
        gl.glVertex2f(right, top);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f(left, top);
        gl.glTexCoord2f(0.0F, texV);
        gl.glVertex2f(left, bottom);
        gl.glTexCoord2f(texU, texV);
        gl.glVertex2f(right, bottom);
        gl.glEnd();
    }
    */
}

// client!cf.b (IIII)V
void GlSprite::renderTiled(jint x, jint y, jint tilesX, jint tilesY) {
    RT4_NOT_PORTED("GlSprite.renderTiled(int, int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DReplace();
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        float totalU = texU * (float) tilesX;
        float totalV = texV * (float) tilesY;
        int left = x + this.xOffset;
        int right = left + this.width * tilesX;
        int top = GlRenderer.canvasHeight - y - this.yOffset;
        int bottom = top - this.height * tilesY;
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glTexCoord2f(totalU, 0.0F);
        gl.glVertex2f((float) right, (float) top);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f((float) left, (float) top);
        gl.glTexCoord2f(0.0F, totalV);
        gl.glVertex2f((float) left, (float) bottom);
        gl.glTexCoord2f(totalU, totalV);
        gl.glVertex2f((float) right, (float) bottom);
        gl.glEnd();
    }
    */
}

// client!cf.a ([I)V
void GlSprite::uploadPixels(jvm::JArray<jint> srcPixels) {
    RT4_NOT_PORTED("GlSprite.uploadPixels(int[])");
    /* Java:
    {
        this.powerOfTwoWidth = IntUtils.clp2(this.width);
        this.powerOfTwoHeight = IntUtils.clp2(this.height);
        byte[] rgba = new byte[this.powerOfTwoWidth * this.powerOfTwoHeight * 4];
        int destOff = 0;
        int srcOff = 0;
        int rowPadding = (this.powerOfTwoWidth - this.width) * 4;
        for (int y = 0; y < this.height; y++) {
            for (int x = 0; x < this.width; x++) {
                int pixel = srcPixels[srcOff++];
                if (pixel == 0) {
                    destOff += 4;
                } else {
                    rgba[destOff++] = (byte) (pixel >> 16);
                    rgba[destOff++] = (byte) (pixel >> 8);
                    rgba[destOff++] = (byte) pixel;
                    rgba[destOff++] = -1;
                }
            }
            destOff += rowPadding;
        }
        ByteBuffer buffer = ByteBuffer.wrap(rgba);
        GL2 gl = GlRenderer.gl;
        if (this.textureId == -1) {
            int[] texIds = new int[1];
            gl.glGenTextures(1, texIds, 0);
            this.textureId = texIds[0];
            this.contextId = GlCleaner.contextId;
        }
        GlRenderer.setTextureId(this.textureId);
        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA, this.powerOfTwoWidth, this.powerOfTwoHeight, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, buffer);
        GlCleaner.onCard2d += buffer.limit() - this.textureDataSize;
        this.textureDataSize = buffer.limit();
    }
    */
}

// client!cf.a (III)V
void GlSprite::renderAlpha(jint x, jint y, jint alpha) {
    RT4_NOT_PORTED("GlSprite.renderAlpha(int, int, int)");
    /* Java:
    {
        GlRenderer.begin2DModulateAlt();
        int drawX = x + this.xOffset;
        int drawY = y + this.yOffset;
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        this.setTextureFilter(1);
        gl.glColor4f(1.0F, 1.0F, 1.0F, (float) alpha / 256.0F);
        gl.glTranslatef((float) drawX, (float) (GlRenderer.canvasHeight - drawY), 0.0F);
        gl.glCallList(this.displayListId);
        gl.glLoadIdentity();
    }
    */
}

// client!cf.a ()V
void GlSprite::compileDisplayList() {
    RT4_NOT_PORTED("GlSprite.compileDisplayList()");
    /* Java:
    {
        float texU = (float) this.width / (float) this.powerOfTwoWidth;
        float texV = (float) this.height / (float) this.powerOfTwoHeight;
        GL2 gl = GlRenderer.gl;
        if (this.displayListId == -1) {
            this.displayListId = gl.glGenLists(1);
            this.contextId = GlCleaner.contextId;
        }
        gl.glNewList(this.displayListId, GL2.GL_COMPILE);
        gl.glBegin(GL2.GL_TRIANGLE_FAN);
        gl.glTexCoord2f(texU, 0.0F);
        gl.glVertex2f((float) this.width, 0.0F);
        gl.glTexCoord2f(0.0F, 0.0F);
        gl.glVertex2f(0.0F, 0.0F);
        gl.glTexCoord2f(0.0F, texV);
        gl.glVertex2f(0.0F, (float) -this.height);
        gl.glTexCoord2f(texU, texV);
        gl.glVertex2f((float) this.width, (float) -this.height);
        gl.glEnd();
        gl.glEndList();
    }
    */
}


} // namespace rt4
