#include "graphics/GlFont.h"

#include "core/IntUtils.h"
#include "graphics/Font.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/HudFilter.h"
#include "graphics/Sprite.h"
#include "platform/OpenGL.h"

namespace rt4 {

Ref<GlSprite> GlFont::masked;

GlFont::GlFont(Array<int8_t> bytes, Array<int> xOffsets, Array<int> yOffsets, Array<int> innerWidths, Array<int> innerHeights, Array<Array<int8_t>> pixels) : Font(bytes, xOffsets, yOffsets, innerWidths, innerHeights) {
    createTexture(pixels);
    createLists();
}

GlFont::~GlFont() {
    GlFont::finalize();   // Java ran finalize() when the object became unreachable
}

void GlFont::clearLineMask() {
    masked = nullptr;
}

void GlFont::setLineMask(Ref<GlSprite> sprite) {
    if (sprite->height != GlRaster::clipBottom - GlRaster::clipTop) {
        throw jvm::IllegalArgumentException();
    }
    masked = sprite;
}

void GlFont::finalize() {
    if (textureId != -1) {
        GlCleaner::deleteTexture2d(textureId, size, contextId);
        textureId = -1;
        size = 0;
    }
    if (listIds != nullptr) {
        for (int i = 0; i < listIds.length(); i++) {
            GlCleaner::deleteList(listIds[i], contextId);
        }
        listIds = nullptr;
    }
}

void GlFont::renderGlyph(int glyph, int x, int y, int width, int height, int color) {
    if (masked == nullptr) {
        GlRenderer::begin2DModulate();
        GlRenderer::setTextureId(textureId);
        const int cell = powerOfTwoSize / 16;
        const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, spriteInnerWidths[glyph], spriteInnerHeights[glyph], HudFilter::Sharp::TINT);
        glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
        glTranslatef((float)x, (float)(GlRenderer::canvasHeight - y), 0.0f);
        glCallList(listIds[glyph]);
        glLoadIdentity();
        return;
    }
    GlRenderer::begin2DModulate();
    glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    glTranslatef((float)x, (float)(GlRenderer::canvasHeight - y), 0.0f);
    float s0 = (float)(glyph % 16) / 16.0f;
    float t0 = (float)(glyph / 16) / 16.0f;
    float s1 = s0 + (float)spriteInnerWidths[glyph] / (float)powerOfTwoSize;
    float t1 = t0 + (float)spriteInnerHeights[glyph] / (float)powerOfTwoSize;
    GlRenderer::setTextureId(textureId);
    const int cell = powerOfTwoSize / 16;
    const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, spriteInnerWidths[glyph], spriteInnerHeights[glyph], HudFilter::Sharp::TINT | HudFilter::Sharp::MASK);
    Ref<GlSprite> mask = masked;
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, mask->textureId);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PREVIOUS);
    float maskX0 = (float)(x - GlRaster::clipLeft) / (float)mask->powerOfTwoWidth;
    float maskY0 = (float)(y - GlRaster::clipTop) / (float)mask->powerOfTwoHeight;
    float maskX1 = (float)(x + width - GlRaster::clipLeft) / (float)mask->powerOfTwoWidth;
    float maskY1 = (float)(y + height - GlRaster::clipTop) / (float)mask->powerOfTwoHeight;
    glBegin(GL_TRIANGLE_FAN);
    glMultiTexCoord2f(33985, maskX1, maskY0);
    glTexCoord2f(s1, t0);
    glVertex2f((float)spriteInnerWidths[glyph], 0.0f);
    glMultiTexCoord2f(33985, maskX0, maskY0);
    glTexCoord2f(s0, t0);
    glVertex2f(0.0f, 0.0f);
    glMultiTexCoord2f(33985, maskX0, maskY1);
    glTexCoord2f(s0, t1);
    glVertex2f(0.0f, (float)(-spriteInnerHeights[glyph]));
    glMultiTexCoord2f(33985, maskX1, maskY1);
    glTexCoord2f(s1, t1);
    glVertex2f((float)spriteInnerWidths[glyph], (float)(-spriteInnerHeights[glyph]));
    glEnd();
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
    glLoadIdentity();
}

void GlFont::renderGlyphTransparent(int glyph, int x, int y, int width, int height, int color, int alpha) {
    GlRenderer::begin2DModulate();
    GlRenderer::setTextureId(textureId);
    const int cell = powerOfTwoSize / 16;
    const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, spriteInnerWidths[glyph], spriteInnerHeights[glyph], HudFilter::Sharp::TINT);
    glColor4ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color, alpha > 255 ? (int8_t)-1 : (int8_t)alpha);
    glTranslatef((float)x, (float)(GlRenderer::canvasHeight - y), 0.0f);
    glCallList(listIds[glyph]);
    glLoadIdentity();
}

void GlFont::createLists() {
    if (listIds != nullptr) {
        return;
    }
    listIds = Array<int>(256);
    for (int i = 0; i < 256; i++) {
        float s0 = (float)(i % 16) / 16.0f;
        float t0 = (float)(i / 16) / 16.0f;
        float s1 = s0 + (float)spriteInnerWidths[i] / (float)powerOfTwoSize;
        float t1 = t0 + (float)spriteInnerHeights[i] / (float)powerOfTwoSize;
        listIds[i] = glGenLists(1);
        glNewList(listIds[i], GL_COMPILE);
        glBegin(GL_TRIANGLE_FAN);
        glTexCoord2f(s1, t0);
        glVertex2f((float)spriteInnerWidths[i], 0.0f);
        glTexCoord2f(s0, t0);
        glVertex2f(0.0f, 0.0f);
        glTexCoord2f(s0, t1);
        glVertex2f(0.0f, (float)(-spriteInnerHeights[i]));
        glTexCoord2f(s1, t1);
        glVertex2f((float)spriteInnerWidths[i], (float)(-spriteInnerHeights[i]));
        glEnd();
        glEndList();
    }
    contextId = GlCleaner::contextId;
}

void GlFont::createTexture(Array<Array<int8_t>> pixels) {
    if (textureId != -1) {
        return;
    }
    powerOfTwoSize = 0;
    for (int i = 0; i < 256; i++) {
        if (spriteInnerHeights[i] > powerOfTwoSize) {
            powerOfTwoSize = spriteInnerHeights[i];
        }
        if (spriteInnerWidths[i] > powerOfTwoSize) {
            powerOfTwoSize = spriteInnerWidths[i];
        }
    }
    powerOfTwoSize *= 16;
    powerOfTwoSize = ints::roundUpToPowerOf2(powerOfTwoSize);
    int glyphSize = powerOfTwoSize / 16;
    Array<int8_t> dest = Array<int8_t>(powerOfTwoSize * powerOfTwoSize * 2);
    for (int i = 0; i < 256; i++) {
        int s = i % 16 * glyphSize;
        int t = i / 16 * glyphSize;
        int destIndex = (t * powerOfTwoSize + s) * 2;
        int srcIndex = 0;
        int height = spriteInnerHeights[i];
        int width = spriteInnerWidths[i];
        Array<int8_t> src = pixels[i];
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (src[srcIndex++] == 0) {
                    destIndex += 2;
                } else {
                    dest[destIndex++] = (int8_t)-1;
                    dest[destIndex++] = (int8_t)-1;
                }
            }
            destIndex += (powerOfTwoSize - width) * 2;
        }
    }
    if (textureId == -1) {
        textureId = platform::OpenGl::newTexture();
        contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, powerOfTwoSize, powerOfTwoSize, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, dest.data());
    GlCleaner::onCard2d += dest.length() - size;
    size = dest.length();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

} // namespace rt4
