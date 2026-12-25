// rt4/GlSprite.java -> C++11. Hand-ported.
#include "rt4/GlSprite.h"

#include <cmath>

#include "rt4/GlCleaner.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/HudFilter.h"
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
GlSprite::GlSprite(jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels)
    : GlSprite(Deferred(), innerWidth, innerHeight, xOffset, yOffset, width, height, pixels) {
    this->upload();
}

// client!cf.<init> (Lclient!mm;)V
GlSprite::GlSprite(jvm::Ref<SoftwareSprite> src) : GlSprite(Deferred(), src) {
    this->upload();
}

GlSprite::GlSprite(Deferred, jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
}

GlSprite::GlSprite(Deferred, jvm::Ref<SoftwareSprite> src) {
    this->innerWidth = src->innerWidth;
    this->innerHeight = src->innerHeight;
    this->xOffset = src->xOffset;
    this->yOffset = src->yOffset;
    this->width = src->width;
    this->height = src->height;
    this->pixels = src->pixels;
}

void GlSprite::upload() {
    this->uploadPixels(this->pixels);
    this->compileDisplayList();
}

GlSprite::~GlSprite() {
    GlSprite::finalize();   // Java ran finalize() when the object became unreachable
}

// client!cf.d (I)V
void GlSprite::setTextureFilter(jint mode) {
    if (this->filterMode == mode) {
        return;
    }
    this->filterMode = mode;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (mode == 2) {
        gl->glTexParameteri(3553, 10241, 9729);
        gl->glTexParameteri(3553, 10240, 9729);
    } else {
        gl->glTexParameteri(3553, 10241, 9728);
        gl->glTexParameteri(3553, 10240, 9728);
    }
}

// client!cf.a (IILclient!cf;)V
void GlSprite::renderClipped(jint x, jint y, jvm::Ref<GlSprite> clipMask) {
    if (clipMask == nullptr) {
        return;
    }
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(clipMask->textureId);
    clipMask->setTextureFilter(1);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::MASK);
    gl->glActiveTexture(33985);
    gl->glEnable(3553);
    gl->glBindTexture(3553, clipMask->textureId);
    gl->glTexEnvi(8960, 34161, 7681);
    gl->glTexEnvi(8960, 34176, 34168);
    jfloat clipU0 = (jfloat)(x - GlRaster::clipLeft) / (jfloat)clipMask->powerOfTwoWidth;
    jfloat clipV0 = (jfloat)(y - GlRaster::clipTop) / (jfloat)clipMask->powerOfTwoHeight;
    jfloat clipU1 = (jfloat)(x + this->width - GlRaster::clipLeft) / (jfloat)clipMask->powerOfTwoWidth;
    jfloat clipV1 = (jfloat)(y + this->height - GlRaster::clipTop) / (jfloat)clipMask->powerOfTwoHeight;
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    gl->glMultiTexCoord2f(33985, clipU1, clipV0);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f((jfloat)(drawX + this->width), (jfloat)(GlRenderer::canvasHeight - drawY));
    gl->glMultiTexCoord2f(33985, clipU0, clipV0);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY));
    gl->glMultiTexCoord2f(33985, clipU0, clipV1);
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY - this->height));
    gl->glMultiTexCoord2f(33985, clipU1, clipV1);
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f((jfloat)(drawX + this->width), (jfloat)(GlRenderer::canvasHeight - drawY - this->height));
    gl->glEnd();
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glDisable(3553);
    gl->glActiveTexture(33984);
}

// client!cf.c (IIIII)V
void GlSprite::renderTiledAlpha(jint x, jint y, jint alpha, jint tilesX, jint tilesY) {
    GlRenderer::begin2DModulateAlt();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::TINT | HudFilter::Sharp::TILE);
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    jfloat totalU = texU * (jfloat)tilesX;
    jfloat totalV = texV * (jfloat)tilesY;
    jint left = x + this->xOffset;
    jint right = left + this->width * tilesX;
    jint top = GlRenderer::canvasHeight - y - this->yOffset;
    jint bottom = top - this->height * tilesY;
    jfloat alphaF = (jfloat)alpha / 256.0f;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, alphaF);
    gl->glTexCoord2f(totalU, 0.0f);
    gl->glVertex2f((jfloat)right, (jfloat)top);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((jfloat)left, (jfloat)top);
    gl->glTexCoord2f(0.0f, totalV);
    gl->glVertex2f((jfloat)left, (jfloat)bottom);
    gl->glTexCoord2f(totalU, totalV);
    gl->glVertex2f((jfloat)right, (jfloat)bottom);
    gl->glEnd();
}

// client!cf.a (IIIIIIIILclient!cf;)V
void GlSprite::renderRotatedTransparent(jint x, jint y, jint destWidth, jint destHeight, jint srcX, jint srcY, jint angle, jint zoom, jvm::Ref<GlSprite> clipMask) {
    if (clipMask == nullptr) {
        return;
    }
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(clipMask->textureId);
    clipMask->setTextureFilter(1);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    if (GlobalConfig::BILINEAR_MINIMAP) {
        this->setTextureFilter(2);
    } else {
        this->setTextureFilter(1);
    }
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::MASK);
    gl->glActiveTexture(33985);
    gl->glEnable(3553);
    gl->glBindTexture(3553, clipMask->textureId);
    gl->glTexEnvi(8960, 34161, 7681);
    gl->glTexEnvi(8960, 34176, 34168);
    jint halfW = -destWidth / 2;
    jint halfH = -destHeight / 2;
    jint halfWPos = -halfW;
    jint halfHPos = -halfH;
    jint sinAngle = jvm::d2i((std::sin((jdouble)angle / 326.11) * 65536.0));
    jint cosAngle = jvm::d2i((std::cos((jdouble)angle / 326.11) * 65536.0));
    jint scaledSin = (sinAngle * zoom) >> 8;
    jint scaledCos = (cosAngle * zoom) >> 8;
    jint tlX = (srcX << 16) + halfH * scaledSin + halfW * scaledCos;
    jint tlY = (srcY << 16) + (halfH * scaledCos - halfW * scaledSin);
    jint trX = (srcX << 16) + halfH * scaledSin + halfWPos * scaledCos;
    jint trY = (srcY << 16) + (halfH * scaledCos - halfWPos * scaledSin);
    jint blX = (srcX << 16) + halfHPos * scaledSin + halfW * scaledCos;
    jint blY = (srcY << 16) + (halfHPos * scaledCos - halfW * scaledSin);
    jint brX = (srcX << 16) + halfHPos * scaledSin + halfWPos * scaledCos;
    jint brY = (srcY << 16) + (halfHPos * scaledCos - halfWPos * scaledSin);
    jfloat maskU = (jfloat)clipMask->width / (jfloat)clipMask->powerOfTwoWidth;
    jfloat maskV = (jfloat)clipMask->height / (jfloat)clipMask->powerOfTwoHeight;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    jfloat texWidthF = (jfloat)this->powerOfTwoWidth * 65536.0f;
    jfloat texHeightF = (jfloat)(this->powerOfTwoHeight * 65536);
    gl->glMultiTexCoord2f(33985, maskU, 0.0f);
    gl->glTexCoord2f((jfloat)trX / texWidthF, (jfloat)trY / texHeightF);
    gl->glVertex2f((jfloat)(x + destWidth), (jfloat)(GlRenderer::canvasHeight - y));
    gl->glMultiTexCoord2f(33985, 0.0f, 0.0f);
    gl->glTexCoord2f((jfloat)tlX / texWidthF, (jfloat)tlY / texHeightF);
    gl->glVertex2f((jfloat)x, (jfloat)(GlRenderer::canvasHeight - y));
    gl->glMultiTexCoord2f(33985, 0.0f, maskV);
    gl->glTexCoord2f((jfloat)blX / texWidthF, (jfloat)blY / texHeightF);
    gl->glVertex2f((jfloat)x, (jfloat)(GlRenderer::canvasHeight - y - destHeight));
    gl->glMultiTexCoord2f(33985, maskU, maskV);
    gl->glTexCoord2f((jfloat)brX / texWidthF, (jfloat)brY / texHeightF);
    gl->glVertex2f((jfloat)(x + destWidth), (jfloat)(GlRenderer::canvasHeight - y - destHeight));
    gl->glEnd();
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glDisable(3553);
    gl->glActiveTexture(33984);
}

// client!cf.d (II)V
void GlSprite::renderHorizontalFlip(jint x, jint y) {
    GlRenderer::begin2DReplace();
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, 0);
    gl->glTranslatef((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY), 0.0f);
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    gl->glBegin(6);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((jfloat)this->width, 0.0f);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f(0.0f, (jfloat)(-this->height));
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f((jfloat)this->width, (jfloat)(-this->height));
    gl->glEnd();
    gl->glLoadIdentity();
}

// client!cf.e (II)V
void GlSprite::render(jint x, jint y) {
    GlRenderer::begin2DReplace();
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, 0);
    gl->glTranslatef((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!cf.b (IIIIII)V
void GlSprite::renderRotatedFixed(jint centerX, jint centerY, jint angle) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(2);
    const HudFilter filter(0, 0, this->width, this->height, 0);
    jint originX = 240 - (this->xOffset << 4);
    jint originY = 240 - (this->yOffset << 4);
    gl->glTranslatef((jfloat)centerX / 16.0f, (jfloat)GlRenderer::canvasHeight - (jfloat)centerY / 16.0f, 0.0f);
    gl->glRotatef((jfloat)(-angle) * 0.005493164f, 0.0f, 0.0f, 1.0f);
    gl->glTranslatef((jfloat)(-originX) / 16.0f, (jfloat)originY / 16.0f, 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!cf.a (IIII)V
void GlSprite::renderResized(jint x, jint y, jint destWidth, jint destHeight) {
    if ((destWidth <= 0) || (destHeight <= 0)) {
        return;
    }
    GlRenderer::begin2DReplace();
    jint srcWidth = this->width;
    jint srcHeight = this->height;
    jint srcOffX = 0;
    jint srcOffY = 0;
    jint totalWidth = this->innerWidth;
    jint totalHeight = this->innerHeight;
    jint scaleX = jvm::idiv((totalWidth << 16), destWidth);
    jint scaleY = jvm::idiv((totalHeight << 16), destHeight);
    jint adj = 0;
    if (this->xOffset > 0) {
        adj = jvm::idiv(((this->xOffset << 16) + scaleX - 1), scaleX);
        x += adj;
        srcOffX = adj * scaleX - (this->xOffset << 16);
    }
    if (this->yOffset > 0) {
        adj = jvm::idiv(((this->yOffset << 16) + scaleY - 1), scaleY);
        y += adj;
        srcOffY = adj * scaleY - (this->yOffset << 16);
    }
    if (srcWidth < totalWidth) {
        destWidth = jvm::idiv(((srcWidth << 16) + scaleX - srcOffX - 1), scaleX);
    }
    if (srcHeight < totalHeight) {
        destHeight = jvm::idiv(((srcHeight << 16) + scaleY - srcOffY - 1), scaleY);
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(2);
    jfloat left = (jfloat)x;
    jfloat right = left + (jfloat)destWidth;
    jfloat top = (jfloat)(GlRenderer::canvasHeight - y);
    jfloat bottom = top - (jfloat)destHeight;
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    gl->glBegin(6);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f(right, top);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f(left, top);
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f(left, bottom);
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f(right, bottom);
    gl->glEnd();
}

// client!cf.c (II)V
void GlSprite::drawPixels(jint x, jint y) {
    GlRenderer::begin2DReplace();
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, 0);
    gl->glTranslatef((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!cf.finalize ()V
void GlSprite::finalize() {
    if (this->textureId != -1) {
        GlCleaner::deleteTexture2d(this->textureId, this->textureDataSize, this->contextId);
        this->textureId = -1;
        this->textureDataSize = 0;
    }
    if (this->displayListId != -1) {
        GlCleaner::deleteList(this->displayListId, this->contextId);
        this->displayListId = -1;
    }
    (void)0;
}

// client!cf.a (IIIIII)V
void GlSprite::drawRotatedScaled(jint pivotX, jint pivotY, jint centerX, jint centerY, jint angle, jint scale) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, 0);
    jint originX = pivotX - (this->xOffset << 4);
    jint originY = pivotY - (this->yOffset << 4);
    gl->glTranslatef((jfloat)centerX / 16.0f, (jfloat)GlRenderer::canvasHeight - (jfloat)centerY / 16.0f, 0.0f);
    gl->glRotatef((jfloat)angle * 0.005493164f, 0.0f, 0.0f, 1.0f);
    if (scale != 4096) {
        gl->glScalef((jfloat)scale / 4096.0f, (jfloat)scale / 4096.0f, 0.0f);
    }
    gl->glTranslatef((jfloat)(-originX) / 16.0f, (jfloat)originY / 16.0f, 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!cf.b (IIIII)V
void GlSprite::renderAlpha(jint x, jint y, jint destWidth, jint destHeight, jint alpha) {
    if ((destWidth <= 0) || (destHeight <= 0)) {
        return;
    }
    GlRenderer::begin2DModulateAlt();
    jint srcWidth = this->width;
    jint srcHeight = this->height;
    jint srcOffX = 0;
    jint srcOffY = 0;
    jint totalWidth = this->innerWidth;
    jint totalHeight = this->innerHeight;
    jint scaleX = jvm::idiv((totalWidth << 16), destWidth);
    jint scaleY = jvm::idiv((totalHeight << 16), destHeight);
    jint adj = 0;
    if (this->xOffset > 0) {
        adj = jvm::idiv(((this->xOffset << 16) + scaleX - 1), scaleX);
        x += adj;
        srcOffX = adj * scaleX - (this->xOffset << 16);
    }
    if (this->yOffset > 0) {
        adj = jvm::idiv(((this->yOffset << 16) + scaleY - 1), scaleY);
        y += adj;
        srcOffY = adj * scaleY - (this->yOffset << 16);
    }
    if (srcWidth < totalWidth) {
        destWidth = jvm::idiv(((srcWidth << 16) + scaleX - srcOffX - 1), scaleX);
    }
    if (srcHeight < totalHeight) {
        destHeight = jvm::idiv(((srcHeight << 16) + scaleY - srcOffY - 1), scaleY);
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::TINT);
    jfloat left = (jfloat)x;
    jfloat right = left + (jfloat)destWidth;
    jfloat top = (jfloat)(GlRenderer::canvasHeight - y);
    jfloat bottom = top - (jfloat)destHeight;
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    jfloat alphaF = (jfloat)alpha / 256.0f;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, alphaF);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f(right, top);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f(left, top);
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f(left, bottom);
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f(right, bottom);
    gl->glEnd();
}

// client!cf.b (IIII)V
void GlSprite::renderTiled(jint x, jint y, jint tilesX, jint tilesY) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::TILE);
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    jfloat totalU = texU * (jfloat)tilesX;
    jfloat totalV = texV * (jfloat)tilesY;
    jint left = x + this->xOffset;
    jint right = left + this->width * tilesX;
    jint top = GlRenderer::canvasHeight - y - this->yOffset;
    jint bottom = top - this->height * tilesY;
    gl->glBegin(6);
    gl->glTexCoord2f(totalU, 0.0f);
    gl->glVertex2f((jfloat)right, (jfloat)top);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((jfloat)left, (jfloat)top);
    gl->glTexCoord2f(0.0f, totalV);
    gl->glVertex2f((jfloat)left, (jfloat)bottom);
    gl->glTexCoord2f(totalU, totalV);
    gl->glVertex2f((jfloat)right, (jfloat)bottom);
    gl->glEnd();
}

// client!cf.a ([I)V
void GlSprite::uploadPixels(jvm::JArray<jint> srcPixels) {
    this->powerOfTwoWidth = IntUtils::clp2(this->width);
    this->powerOfTwoHeight = IntUtils::clp2(this->height);
    jvm::JArray<jbyte> rgba = jvm::JArray<jbyte>(this->powerOfTwoWidth * this->powerOfTwoHeight * 4);
    jint destOff = 0;
    jint srcOff = 0;
    jint rowPadding = (this->powerOfTwoWidth - this->width) * 4;
    for (jint y = 0; y < this->height; y++) {
        for (jint x = 0; x < this->width; x++) {
            jint pixel = srcPixels[srcOff++];
            if (pixel == 0) {
                destOff += 4;
            } else {
                rgba[destOff++] = (jbyte)(pixel >> 16);
                rgba[destOff++] = (jbyte)(pixel >> 8);
                rgba[destOff++] = (jbyte)pixel;
                rgba[destOff++] = (jbyte)-1;
            }
        }
        destOff += rowPadding;
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(rgba);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->textureId == -1) {
        jvm::JArray<jint> texIds = jvm::JArray<jint>(1);
        gl->glGenTextures(1, texIds, 0);
        this->textureId = texIds[0];
        this->contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(this->textureId);
    gl->glTexImage2D(3553, 0, 6408, this->powerOfTwoWidth, this->powerOfTwoHeight, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buffer));
    GlCleaner::onCard2d += buffer->limit() - this->textureDataSize;
    this->textureDataSize = buffer->limit();
}

// client!cf.a (III)V
void GlSprite::renderAlpha(jint x, jint y, jint alpha) {
    GlRenderer::begin2DModulateAlt();
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setTextureFilter(1);
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::TINT);
    gl->glColor4f(1.0f, 1.0f, 1.0f, (jfloat)alpha / 256.0f);
    gl->glTranslatef((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!cf.a ()V
void GlSprite::compileDisplayList() {
    jfloat texU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat texV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->displayListId == -1) {
        this->displayListId = gl->glGenLists(1);
        this->contextId = GlCleaner::contextId;
    }
    gl->glNewList(this->displayListId, 4864);
    gl->glBegin(6);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f((jfloat)this->width, 0.0f);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f(0.0f, (jfloat)(-this->height));
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f((jfloat)this->width, (jfloat)(-this->height));
    gl->glEnd();
    gl->glEndList();
}


} // namespace rt4
