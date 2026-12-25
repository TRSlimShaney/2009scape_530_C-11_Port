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

GlSprite::GlSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int> pixels)
    : GlSprite(Deferred(), innerWidth, innerHeight, xOffset, yOffset, width, height, pixels) {
    upload();
}

GlSprite::GlSprite(jvm::Ref<SoftwareSprite> src) : GlSprite(Deferred(), src) {
    upload();
}

GlSprite::GlSprite(Deferred, int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int> pixels) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
}

GlSprite::GlSprite(Deferred, jvm::Ref<SoftwareSprite> src) {
    innerWidth = src->innerWidth;
    innerHeight = src->innerHeight;
    xOffset = src->xOffset;
    yOffset = src->yOffset;
    width = src->width;
    height = src->height;
    pixels = src->pixels;
}

void GlSprite::upload() {
    uploadPixels(pixels);
    compileDisplayList();
}

GlSprite::~GlSprite() {
    GlSprite::finalize();   // Java ran finalize() when the object became unreachable
}

void GlSprite::setTextureFilter(int mode) {
    if (filterMode == mode) {
        return;
    }
    filterMode = mode;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (mode == 2) {
        gl->glTexParameteri(3553, 10241, 9729);
        gl->glTexParameteri(3553, 10240, 9729);
    } else {
        gl->glTexParameteri(3553, 10241, 9728);
        gl->glTexParameteri(3553, 10240, 9728);
    }
}

void GlSprite::renderClipped(int x, int y, jvm::Ref<GlSprite> clipMask) {
    if (clipMask == nullptr) {
        return;
    }
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(clipMask->textureId);
    clipMask->setTextureFilter(1);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::MASK);
    gl->glActiveTexture(33985);
    gl->glEnable(3553);
    gl->glBindTexture(3553, clipMask->textureId);
    gl->glTexEnvi(8960, 34161, 7681);
    gl->glTexEnvi(8960, 34176, 34168);
    float clipU0 = (float)(x - GlRaster::clipLeft) / (float)clipMask->powerOfTwoWidth;
    float clipV0 = (float)(y - GlRaster::clipTop) / (float)clipMask->powerOfTwoHeight;
    float clipU1 = (float)(x + width - GlRaster::clipLeft) / (float)clipMask->powerOfTwoWidth;
    float clipV1 = (float)(y + height - GlRaster::clipTop) / (float)clipMask->powerOfTwoHeight;
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    gl->glMultiTexCoord2f(33985, clipU1, clipV0);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f((float)(drawX + width), (float)(GlRenderer::canvasHeight - drawY));
    gl->glMultiTexCoord2f(33985, clipU0, clipV0);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((float)drawX, (float)(GlRenderer::canvasHeight - drawY));
    gl->glMultiTexCoord2f(33985, clipU0, clipV1);
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f((float)drawX, (float)(GlRenderer::canvasHeight - drawY - height));
    gl->glMultiTexCoord2f(33985, clipU1, clipV1);
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f((float)(drawX + width), (float)(GlRenderer::canvasHeight - drawY - height));
    gl->glEnd();
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glDisable(3553);
    gl->glActiveTexture(33984);
}

void GlSprite::renderTiledAlpha(int x, int y, int alpha, int tilesX, int tilesY) {
    GlRenderer::begin2DModulateAlt();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TINT | HudFilter::Sharp::TILE);
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    float totalU = texU * (float)tilesX;
    float totalV = texV * (float)tilesY;
    int left = x + xOffset;
    int right = left + width * tilesX;
    int top = GlRenderer::canvasHeight - y - yOffset;
    int bottom = top - height * tilesY;
    float alphaF = (float)alpha / 256.0f;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, alphaF);
    gl->glTexCoord2f(totalU, 0.0f);
    gl->glVertex2f((float)right, (float)top);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((float)left, (float)top);
    gl->glTexCoord2f(0.0f, totalV);
    gl->glVertex2f((float)left, (float)bottom);
    gl->glTexCoord2f(totalU, totalV);
    gl->glVertex2f((float)right, (float)bottom);
    gl->glEnd();
}

void GlSprite::renderRotatedTransparent(int x, int y, int destWidth, int destHeight, int srcX, int srcY, int angle, int zoom, jvm::Ref<GlSprite> clipMask) {
    if (clipMask == nullptr) {
        return;
    }
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(clipMask->textureId);
    clipMask->setTextureFilter(1);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    if (GlobalConfig::BILINEAR_MINIMAP) {
        setTextureFilter(2);
    } else {
        setTextureFilter(1);
    }
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::MASK);
    gl->glActiveTexture(33985);
    gl->glEnable(3553);
    gl->glBindTexture(3553, clipMask->textureId);
    gl->glTexEnvi(8960, 34161, 7681);
    gl->glTexEnvi(8960, 34176, 34168);
    int halfW = -destWidth / 2;
    int halfH = -destHeight / 2;
    int halfWPos = -halfW;
    int halfHPos = -halfH;
    int sinAngle = jvm::d2i((std::sin((double)angle / 326.11) * 65536.0));
    int cosAngle = jvm::d2i((std::cos((double)angle / 326.11) * 65536.0));
    int scaledSin = (sinAngle * zoom) >> 8;
    int scaledCos = (cosAngle * zoom) >> 8;
    int tlX = (srcX << 16) + halfH * scaledSin + halfW * scaledCos;
    int tlY = (srcY << 16) + (halfH * scaledCos - halfW * scaledSin);
    int trX = (srcX << 16) + halfH * scaledSin + halfWPos * scaledCos;
    int trY = (srcY << 16) + (halfH * scaledCos - halfWPos * scaledSin);
    int blX = (srcX << 16) + halfHPos * scaledSin + halfW * scaledCos;
    int blY = (srcY << 16) + (halfHPos * scaledCos - halfW * scaledSin);
    int brX = (srcX << 16) + halfHPos * scaledSin + halfWPos * scaledCos;
    int brY = (srcY << 16) + (halfHPos * scaledCos - halfWPos * scaledSin);
    float maskU = (float)clipMask->width / (float)clipMask->powerOfTwoWidth;
    float maskV = (float)clipMask->height / (float)clipMask->powerOfTwoHeight;
    gl->glBegin(6);
    gl->glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    float texWidthF = (float)powerOfTwoWidth * 65536.0f;
    float texHeightF = (float)(powerOfTwoHeight * 65536);
    gl->glMultiTexCoord2f(33985, maskU, 0.0f);
    gl->glTexCoord2f((float)trX / texWidthF, (float)trY / texHeightF);
    gl->glVertex2f((float)(x + destWidth), (float)(GlRenderer::canvasHeight - y));
    gl->glMultiTexCoord2f(33985, 0.0f, 0.0f);
    gl->glTexCoord2f((float)tlX / texWidthF, (float)tlY / texHeightF);
    gl->glVertex2f((float)x, (float)(GlRenderer::canvasHeight - y));
    gl->glMultiTexCoord2f(33985, 0.0f, maskV);
    gl->glTexCoord2f((float)blX / texWidthF, (float)blY / texHeightF);
    gl->glVertex2f((float)x, (float)(GlRenderer::canvasHeight - y - destHeight));
    gl->glMultiTexCoord2f(33985, maskU, maskV);
    gl->glTexCoord2f((float)brX / texWidthF, (float)brY / texHeightF);
    gl->glVertex2f((float)(x + destWidth), (float)(GlRenderer::canvasHeight - y - destHeight));
    gl->glEnd();
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glDisable(3553);
    gl->glActiveTexture(33984);
}

void GlSprite::renderHorizontalFlip(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    gl->glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    gl->glBegin(6);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((float)width, 0.0f);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f(0.0f, (float)(-height));
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f((float)width, (float)(-height));
    gl->glEnd();
    gl->glLoadIdentity();
}

void GlSprite::render(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    gl->glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlSprite::renderRotatedFixed(int centerX, int centerY, int angle) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(2);
    const HudFilter filter(0, 0, width, height, 0);
    int originX = 240 - (xOffset << 4);
    int originY = 240 - (yOffset << 4);
    gl->glTranslatef((float)centerX / 16.0f, (float)GlRenderer::canvasHeight - (float)centerY / 16.0f, 0.0f);
    gl->glRotatef((float)(-angle) * 0.005493164f, 0.0f, 0.0f, 1.0f);
    gl->glTranslatef((float)(-originX) / 16.0f, (float)originY / 16.0f, 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlSprite::renderResized(int x, int y, int destWidth, int destHeight) {
    if ((destWidth <= 0) || (destHeight <= 0)) {
        return;
    }
    GlRenderer::begin2DReplace();
    int srcWidth = width;
    int srcHeight = height;
    int srcOffX = 0;
    int srcOffY = 0;
    int totalWidth = innerWidth;
    int totalHeight = innerHeight;
    int scaleX = jvm::idiv((totalWidth << 16), destWidth);
    int scaleY = jvm::idiv((totalHeight << 16), destHeight);
    int adj = 0;
    if (xOffset > 0) {
        adj = jvm::idiv(((xOffset << 16) + scaleX - 1), scaleX);
        x += adj;
        srcOffX = adj * scaleX - (xOffset << 16);
    }
    if (yOffset > 0) {
        adj = jvm::idiv(((yOffset << 16) + scaleY - 1), scaleY);
        y += adj;
        srcOffY = adj * scaleY - (yOffset << 16);
    }
    if (srcWidth < totalWidth) {
        destWidth = jvm::idiv(((srcWidth << 16) + scaleX - srcOffX - 1), scaleX);
    }
    if (srcHeight < totalHeight) {
        destHeight = jvm::idiv(((srcHeight << 16) + scaleY - srcOffY - 1), scaleY);
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(2);
    float left = (float)x;
    float right = left + (float)destWidth;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)destHeight;
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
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

void GlSprite::drawPixels(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    gl->glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlSprite::finalize() {
    if (textureId != -1) {
        GlCleaner::deleteTexture2d(textureId, textureDataSize, contextId);
        textureId = -1;
        textureDataSize = 0;
    }
    if (displayListId != -1) {
        GlCleaner::deleteList(displayListId, contextId);
        displayListId = -1;
    }
    (void)0;
}

void GlSprite::drawRotatedScaled(int pivotX, int pivotY, int centerX, int centerY, int angle, int scale) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    int originX = pivotX - (xOffset << 4);
    int originY = pivotY - (yOffset << 4);
    gl->glTranslatef((float)centerX / 16.0f, (float)GlRenderer::canvasHeight - (float)centerY / 16.0f, 0.0f);
    gl->glRotatef((float)angle * 0.005493164f, 0.0f, 0.0f, 1.0f);
    if (scale != 4096) {
        gl->glScalef((float)scale / 4096.0f, (float)scale / 4096.0f, 0.0f);
    }
    gl->glTranslatef((float)(-originX) / 16.0f, (float)originY / 16.0f, 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlSprite::renderAlpha(int x, int y, int destWidth, int destHeight, int alpha) {
    if ((destWidth <= 0) || (destHeight <= 0)) {
        return;
    }
    GlRenderer::begin2DModulateAlt();
    int srcWidth = width;
    int srcHeight = height;
    int srcOffX = 0;
    int srcOffY = 0;
    int totalWidth = innerWidth;
    int totalHeight = innerHeight;
    int scaleX = jvm::idiv((totalWidth << 16), destWidth);
    int scaleY = jvm::idiv((totalHeight << 16), destHeight);
    int adj = 0;
    if (xOffset > 0) {
        adj = jvm::idiv(((xOffset << 16) + scaleX - 1), scaleX);
        x += adj;
        srcOffX = adj * scaleX - (xOffset << 16);
    }
    if (yOffset > 0) {
        adj = jvm::idiv(((yOffset << 16) + scaleY - 1), scaleY);
        y += adj;
        srcOffY = adj * scaleY - (yOffset << 16);
    }
    if (srcWidth < totalWidth) {
        destWidth = jvm::idiv(((srcWidth << 16) + scaleX - srcOffX - 1), scaleX);
    }
    if (srcHeight < totalHeight) {
        destHeight = jvm::idiv(((srcHeight << 16) + scaleY - srcOffY - 1), scaleY);
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TINT);
    float left = (float)x;
    float right = left + (float)destWidth;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)destHeight;
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    float alphaF = (float)alpha / 256.0f;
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

void GlSprite::renderTiled(int x, int y, int tilesX, int tilesY) {
    GlRenderer::begin2DReplace();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TILE);
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    float totalU = texU * (float)tilesX;
    float totalV = texV * (float)tilesY;
    int left = x + xOffset;
    int right = left + width * tilesX;
    int top = GlRenderer::canvasHeight - y - yOffset;
    int bottom = top - height * tilesY;
    gl->glBegin(6);
    gl->glTexCoord2f(totalU, 0.0f);
    gl->glVertex2f((float)right, (float)top);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f((float)left, (float)top);
    gl->glTexCoord2f(0.0f, totalV);
    gl->glVertex2f((float)left, (float)bottom);
    gl->glTexCoord2f(totalU, totalV);
    gl->glVertex2f((float)right, (float)bottom);
    gl->glEnd();
}

void GlSprite::uploadPixels(jvm::JArray<int> srcPixels) {
    powerOfTwoWidth = IntUtils::clp2(width);
    powerOfTwoHeight = IntUtils::clp2(height);
    jvm::JArray<int8_t> rgba = jvm::JArray<int8_t>(powerOfTwoWidth * powerOfTwoHeight * 4);
    int destOff = 0;
    int srcOff = 0;
    int rowPadding = (powerOfTwoWidth - width) * 4;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int pixel = srcPixels[srcOff++];
            if (pixel == 0) {
                destOff += 4;
            } else {
                rgba[destOff++] = (int8_t)(pixel >> 16);
                rgba[destOff++] = (int8_t)(pixel >> 8);
                rgba[destOff++] = (int8_t)pixel;
                rgba[destOff++] = (int8_t)-1;
            }
        }
        destOff += rowPadding;
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(rgba);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (textureId == -1) {
        jvm::JArray<int> texIds = jvm::JArray<int>(1);
        gl->glGenTextures(1, texIds, 0);
        textureId = texIds[0];
        contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(textureId);
    gl->glTexImage2D(3553, 0, 6408, powerOfTwoWidth, powerOfTwoHeight, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buffer));
    GlCleaner::onCard2d += buffer->limit() - textureDataSize;
    textureDataSize = buffer->limit();
}

void GlSprite::renderAlpha(int x, int y, int alpha) {
    GlRenderer::begin2DModulateAlt();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TINT);
    gl->glColor4f(1.0f, 1.0f, 1.0f, (float)alpha / 256.0f);
    gl->glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlSprite::compileDisplayList() {
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (displayListId == -1) {
        displayListId = gl->glGenLists(1);
        contextId = GlCleaner::contextId;
    }
    gl->glNewList(displayListId, 4864);
    gl->glBegin(6);
    gl->glTexCoord2f(texU, 0.0f);
    gl->glVertex2f((float)width, 0.0f);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glTexCoord2f(0.0f, texV);
    gl->glVertex2f(0.0f, (float)(-height));
    gl->glTexCoord2f(texU, texV);
    gl->glVertex2f((float)width, (float)(-height));
    gl->glEnd();
    gl->glEndList();
}

} // namespace rt4
