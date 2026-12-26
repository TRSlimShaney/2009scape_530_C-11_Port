#include "graphics/GlSprite.h"

#include <cmath>

#include "config/GlobalConfig.h"
#include "core/IntUtils.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/HudFilter.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "platform/OpenGL.h"

namespace rt4 {

GlSprite::GlSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, Array<int> pixels)
    : GlSprite(Deferred(), innerWidth, innerHeight, xOffset, yOffset, width, height, pixels) {
    upload();
}

GlSprite::GlSprite(Ref<SoftwareSprite> src) : GlSprite(Deferred(), src) {
    upload();
}

GlSprite::GlSprite(Deferred, int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, Array<int> pixels) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
}

GlSprite::GlSprite(Deferred, Ref<SoftwareSprite> src) {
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
    if (mode == 2) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
}

void GlSprite::renderClipped(int x, int y, Ref<GlSprite> clipMask) {
    if (clipMask == nullptr) {
        return;
    }
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(clipMask->textureId);
    clipMask->setTextureFilter(1);
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::MASK);
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, clipMask->textureId);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PREVIOUS);
    float clipU0 = (float)(x - GlRaster::clipLeft) / (float)clipMask->powerOfTwoWidth;
    float clipV0 = (float)(y - GlRaster::clipTop) / (float)clipMask->powerOfTwoHeight;
    float clipU1 = (float)(x + width - GlRaster::clipLeft) / (float)clipMask->powerOfTwoWidth;
    float clipV1 = (float)(y + height - GlRaster::clipTop) / (float)clipMask->powerOfTwoHeight;
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    glMultiTexCoord2f(33985, clipU1, clipV0);
    glTexCoord2f(texU, 0.0f);
    glVertex2f((float)(drawX + width), (float)(GlRenderer::canvasHeight - drawY));
    glMultiTexCoord2f(33985, clipU0, clipV0);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f((float)drawX, (float)(GlRenderer::canvasHeight - drawY));
    glMultiTexCoord2f(33985, clipU0, clipV1);
    glTexCoord2f(0.0f, texV);
    glVertex2f((float)drawX, (float)(GlRenderer::canvasHeight - drawY - height));
    glMultiTexCoord2f(33985, clipU1, clipV1);
    glTexCoord2f(texU, texV);
    glVertex2f((float)(drawX + width), (float)(GlRenderer::canvasHeight - drawY - height));
    glEnd();
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}

void GlSprite::renderTiledAlpha(int x, int y, int alpha, int tilesX, int tilesY) {
    GlRenderer::begin2DModulateAlt();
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
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, alphaF);
    glTexCoord2f(totalU, 0.0f);
    glVertex2f((float)right, (float)top);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f((float)left, (float)top);
    glTexCoord2f(0.0f, totalV);
    glVertex2f((float)left, (float)bottom);
    glTexCoord2f(totalU, totalV);
    glVertex2f((float)right, (float)bottom);
    glEnd();
}

void GlSprite::renderRotatedTransparent(int x, int y, int destWidth, int destHeight, int srcX, int srcY, int angle, int zoom, Ref<GlSprite> clipMask) {
    if (clipMask == nullptr) {
        return;
    }
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(clipMask->textureId);
    clipMask->setTextureFilter(1);
    GlRenderer::setTextureId(textureId);
    if (GlobalConfig::BILINEAR_MINIMAP) {
        setTextureFilter(2);
    } else {
        setTextureFilter(1);
    }
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::MASK);
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, clipMask->textureId);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PREVIOUS);
    int halfW = -destWidth / 2;
    int halfH = -destHeight / 2;
    int halfWPos = -halfW;
    int halfHPos = -halfH;
    int sinAngle = truncToInt(std::sin((double)angle / 326.11) * 65536.0);
    int cosAngle = truncToInt(std::cos((double)angle / 326.11) * 65536.0);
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
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    float texWidthF = (float)powerOfTwoWidth * 65536.0f;
    float texHeightF = (float)(powerOfTwoHeight * 65536);
    glMultiTexCoord2f(33985, maskU, 0.0f);
    glTexCoord2f((float)trX / texWidthF, (float)trY / texHeightF);
    glVertex2f((float)(x + destWidth), (float)(GlRenderer::canvasHeight - y));
    glMultiTexCoord2f(33985, 0.0f, 0.0f);
    glTexCoord2f((float)tlX / texWidthF, (float)tlY / texHeightF);
    glVertex2f((float)x, (float)(GlRenderer::canvasHeight - y));
    glMultiTexCoord2f(33985, 0.0f, maskV);
    glTexCoord2f((float)blX / texWidthF, (float)blY / texHeightF);
    glVertex2f((float)x, (float)(GlRenderer::canvasHeight - y - destHeight));
    glMultiTexCoord2f(33985, maskU, maskV);
    glTexCoord2f((float)brX / texWidthF, (float)brY / texHeightF);
    glVertex2f((float)(x + destWidth), (float)(GlRenderer::canvasHeight - y - destHeight));
    glEnd();
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}

void GlSprite::renderHorizontalFlip(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f((float)width, 0.0f);
    glTexCoord2f(texU, 0.0f);
    glVertex2f(0.0f, 0.0f);
    glTexCoord2f(texU, texV);
    glVertex2f(0.0f, (float)(-height));
    glTexCoord2f(0.0f, texV);
    glVertex2f((float)width, (float)(-height));
    glEnd();
    glLoadIdentity();
}

void GlSprite::render(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
}

void GlSprite::renderRotatedFixed(int centerX, int centerY, int angle) {
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(textureId);
    setTextureFilter(2);
    const HudFilter filter(0, 0, width, height, 0);
    int originX = 240 - (xOffset << 4);
    int originY = 240 - (yOffset << 4);
    glTranslatef((float)centerX / 16.0f, (float)GlRenderer::canvasHeight - (float)centerY / 16.0f, 0.0f);
    glRotatef((float)(-angle) * 0.005493164f, 0.0f, 0.0f, 1.0f);
    glTranslatef((float)(-originX) / 16.0f, (float)originY / 16.0f, 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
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
    int scaleX = divide(totalWidth << 16, destWidth);
    int scaleY = divide(totalHeight << 16, destHeight);
    int adj = 0;
    if (xOffset > 0) {
        adj = divide((xOffset << 16) + scaleX - 1, scaleX);
        x += adj;
        srcOffX = adj * scaleX - (xOffset << 16);
    }
    if (yOffset > 0) {
        adj = divide((yOffset << 16) + scaleY - 1, scaleY);
        y += adj;
        srcOffY = adj * scaleY - (yOffset << 16);
    }
    if (srcWidth < totalWidth) {
        destWidth = divide((srcWidth << 16) + scaleX - srcOffX - 1, scaleX);
    }
    if (srcHeight < totalHeight) {
        destHeight = divide((srcHeight << 16) + scaleY - srcOffY - 1, scaleY);
    }
    GlRenderer::setTextureId(textureId);
    setTextureFilter(2);
    float left = (float)x;
    float right = left + (float)destWidth;
    float top = (float)(GlRenderer::canvasHeight - y);
    float bottom = top - (float)destHeight;
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(texU, 0.0f);
    glVertex2f(right, top);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(left, top);
    glTexCoord2f(0.0f, texV);
    glVertex2f(left, bottom);
    glTexCoord2f(texU, texV);
    glVertex2f(right, bottom);
    glEnd();
}

void GlSprite::drawPixels(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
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
}

void GlSprite::drawRotatedScaled(int pivotX, int pivotY, int centerX, int centerY, int angle, int scale) {
    GlRenderer::begin2DReplace();
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, 0);
    int originX = pivotX - (xOffset << 4);
    int originY = pivotY - (yOffset << 4);
    glTranslatef((float)centerX / 16.0f, (float)GlRenderer::canvasHeight - (float)centerY / 16.0f, 0.0f);
    glRotatef((float)angle * 0.005493164f, 0.0f, 0.0f, 1.0f);
    if (scale != 4096) {
        glScalef((float)scale / 4096.0f, (float)scale / 4096.0f, 0.0f);
    }
    glTranslatef((float)(-originX) / 16.0f, (float)originY / 16.0f, 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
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
    int scaleX = divide(totalWidth << 16, destWidth);
    int scaleY = divide(totalHeight << 16, destHeight);
    int adj = 0;
    if (xOffset > 0) {
        adj = divide((xOffset << 16) + scaleX - 1, scaleX);
        x += adj;
        srcOffX = adj * scaleX - (xOffset << 16);
    }
    if (yOffset > 0) {
        adj = divide((yOffset << 16) + scaleY - 1, scaleY);
        y += adj;
        srcOffY = adj * scaleY - (yOffset << 16);
    }
    if (srcWidth < totalWidth) {
        destWidth = divide((srcWidth << 16) + scaleX - srcOffX - 1, scaleX);
    }
    if (srcHeight < totalHeight) {
        destHeight = divide((srcHeight << 16) + scaleY - srcOffY - 1, scaleY);
    }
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
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, alphaF);
    glTexCoord2f(texU, 0.0f);
    glVertex2f(right, top);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(left, top);
    glTexCoord2f(0.0f, texV);
    glVertex2f(left, bottom);
    glTexCoord2f(texU, texV);
    glVertex2f(right, bottom);
    glEnd();
}

void GlSprite::renderTiled(int x, int y, int tilesX, int tilesY) {
    GlRenderer::begin2DReplace();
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
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(totalU, 0.0f);
    glVertex2f((float)right, (float)top);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f((float)left, (float)top);
    glTexCoord2f(0.0f, totalV);
    glVertex2f((float)left, (float)bottom);
    glTexCoord2f(totalU, totalV);
    glVertex2f((float)right, (float)bottom);
    glEnd();
}

void GlSprite::uploadPixels(Array<int> srcPixels) {
    powerOfTwoWidth = ints::roundUpToPowerOf2(width);
    powerOfTwoHeight = ints::roundUpToPowerOf2(height);
    Array<int8_t> rgba = Array<int8_t>(powerOfTwoWidth * powerOfTwoHeight * 4);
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
    if (textureId == -1) {
        textureId = platform::OpenGl::newTexture();
        contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, powerOfTwoWidth, powerOfTwoHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    GlCleaner::onCard2d += rgba.length() - textureDataSize;
    textureDataSize = rgba.length();
}

void GlSprite::renderAlpha(int x, int y, int alpha) {
    GlRenderer::begin2DModulateAlt();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    GlRenderer::setTextureId(textureId);
    setTextureFilter(1);
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TINT);
    glColor4f(1.0f, 1.0f, 1.0f, (float)alpha / 256.0f);
    glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
}

void GlSprite::compileDisplayList() {
    float texU = (float)width / (float)powerOfTwoWidth;
    float texV = (float)height / (float)powerOfTwoHeight;
    if (displayListId == -1) {
        displayListId = glGenLists(1);
        contextId = GlCleaner::contextId;
    }
    glNewList(displayListId, GL_COMPILE);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(texU, 0.0f);
    glVertex2f((float)width, 0.0f);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(0.0f, 0.0f);
    glTexCoord2f(0.0f, texV);
    glVertex2f(0.0f, (float)(-height));
    glTexCoord2f(texU, texV);
    glVertex2f((float)width, (float)(-height));
    glEnd();
    glEndList();
}

} // namespace rt4
