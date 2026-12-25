#include "graphics/GlFont.h"

#include "core/IntUtils.h"
#include "graphics/Font.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/HudFilter.h"
#include "graphics/Sprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<GlSprite> GlFont::masked;

GlFont::GlFont(JArray<int8_t> bytes, JArray<int> xOffsets, JArray<int> yOffsets, JArray<int> innerWidths, JArray<int> innerHeights, JArray<JArray<int8_t>> pixels) : Font(bytes, xOffsets, yOffsets, innerWidths, innerHeights) {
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
    Ref<jext::com_jogamp_opengl_GL2> gl;
    if (masked == nullptr) {
        GlRenderer::begin2DModulate();
        gl = GlRenderer::gl;
        GlRenderer::setTextureId(textureId);
        const int cell = powerOfTwoSize / 16;
        const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, spriteInnerWidths[glyph], spriteInnerHeights[glyph], HudFilter::Sharp::TINT);
        gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
        gl->glTranslatef((float)x, (float)(GlRenderer::canvasHeight - y), 0.0f);
        gl->glCallList(listIds[glyph]);
        gl->glLoadIdentity();
        return;
    }
    GlRenderer::begin2DModulate();
    gl = GlRenderer::gl;
    gl->glColor3ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color);
    gl->glTranslatef((float)x, (float)(GlRenderer::canvasHeight - y), 0.0f);
    float s0 = (float)(glyph % 16) / 16.0f;
    float t0 = (float)(glyph / 16) / 16.0f;
    float s1 = s0 + (float)spriteInnerWidths[glyph] / (float)powerOfTwoSize;
    float t1 = t0 + (float)spriteInnerHeights[glyph] / (float)powerOfTwoSize;
    GlRenderer::setTextureId(textureId);
    const int cell = powerOfTwoSize / 16;
    const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, spriteInnerWidths[glyph], spriteInnerHeights[glyph], HudFilter::Sharp::TINT | HudFilter::Sharp::MASK);
    Ref<GlSprite> mask = masked;
    gl->glActiveTexture(33985);
    gl->glEnable(3553);
    gl->glBindTexture(3553, mask->textureId);
    gl->glTexEnvi(8960, 34161, 7681);
    gl->glTexEnvi(8960, 34176, 34168);
    float maskX0 = (float)(x - GlRaster::clipLeft) / (float)mask->powerOfTwoWidth;
    float maskY0 = (float)(y - GlRaster::clipTop) / (float)mask->powerOfTwoHeight;
    float maskX1 = (float)(x + width - GlRaster::clipLeft) / (float)mask->powerOfTwoWidth;
    float maskY1 = (float)(y + height - GlRaster::clipTop) / (float)mask->powerOfTwoHeight;
    gl->glBegin(6);
    gl->glMultiTexCoord2f(33985, maskX1, maskY0);
    gl->glTexCoord2f(s1, t0);
    gl->glVertex2f((float)spriteInnerWidths[glyph], 0.0f);
    gl->glMultiTexCoord2f(33985, maskX0, maskY0);
    gl->glTexCoord2f(s0, t0);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glMultiTexCoord2f(33985, maskX0, maskY1);
    gl->glTexCoord2f(s0, t1);
    gl->glVertex2f(0.0f, (float)(-spriteInnerHeights[glyph]));
    gl->glMultiTexCoord2f(33985, maskX1, maskY1);
    gl->glTexCoord2f(s1, t1);
    gl->glVertex2f((float)spriteInnerWidths[glyph], (float)(-spriteInnerHeights[glyph]));
    gl->glEnd();
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glDisable(3553);
    gl->glActiveTexture(33984);
    gl->glLoadIdentity();
}

void GlFont::renderGlyphTransparent(int glyph, int x, int y, int width, int height, int color, int alpha) {
    GlRenderer::begin2DModulate();
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    const int cell = powerOfTwoSize / 16;
    const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, spriteInnerWidths[glyph], spriteInnerHeights[glyph], HudFilter::Sharp::TINT);
    gl->glColor4ub((int8_t)(color >> 16), (int8_t)(color >> 8), (int8_t)color, alpha > 255 ? (int8_t)-1 : (int8_t)alpha);
    gl->glTranslatef((float)x, (float)(GlRenderer::canvasHeight - y), 0.0f);
    gl->glCallList(listIds[glyph]);
    gl->glLoadIdentity();
}

void GlFont::createLists() {
    if (listIds != nullptr) {
        return;
    }
    listIds = JArray<int>(256);
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    for (int i = 0; i < 256; i++) {
        float s0 = (float)(i % 16) / 16.0f;
        float t0 = (float)(i / 16) / 16.0f;
        float s1 = s0 + (float)spriteInnerWidths[i] / (float)powerOfTwoSize;
        float t1 = t0 + (float)spriteInnerHeights[i] / (float)powerOfTwoSize;
        listIds[i] = gl->glGenLists(1);
        gl->glNewList(listIds[i], 4864);
        gl->glBegin(6);
        gl->glTexCoord2f(s1, t0);
        gl->glVertex2f((float)spriteInnerWidths[i], 0.0f);
        gl->glTexCoord2f(s0, t0);
        gl->glVertex2f(0.0f, 0.0f);
        gl->glTexCoord2f(s0, t1);
        gl->glVertex2f(0.0f, (float)(-spriteInnerHeights[i]));
        gl->glTexCoord2f(s1, t1);
        gl->glVertex2f((float)spriteInnerWidths[i], (float)(-spriteInnerHeights[i]));
        gl->glEnd();
        gl->glEndList();
    }
    contextId = GlCleaner::contextId;
}

void GlFont::createTexture(JArray<JArray<int8_t>> pixels) {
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
    powerOfTwoSize = IntUtils::clp2(powerOfTwoSize);
    int glyphSize = powerOfTwoSize / 16;
    JArray<int8_t> dest = JArray<int8_t>(powerOfTwoSize * powerOfTwoSize * 2);
    for (int i = 0; i < 256; i++) {
        int s = i % 16 * glyphSize;
        int t = i / 16 * glyphSize;
        int destIndex = (t * powerOfTwoSize + s) * 2;
        int srcIndex = 0;
        int height = spriteInnerHeights[i];
        int width = spriteInnerWidths[i];
        JArray<int8_t> src = pixels[i];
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
    Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(dest);
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (textureId == -1) {
        JArray<int> temp = JArray<int>(1);
        gl->glGenTextures(1, temp, 0);
        textureId = temp[0];
        contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(textureId);
    gl->glTexImage2D(3553, 0, 6410, powerOfTwoSize, powerOfTwoSize, 0, 6410, 5121, Ref<jext::java_nio_Buffer>(buffer));
    GlCleaner::onCard2d += buffer->limit() - size;
    size = buffer->limit();
    gl->glTexParameteri(3553, 10241, 9728);
    gl->glTexParameteri(3553, 10240, 9728);
}

} // namespace rt4
