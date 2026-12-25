// rt4/GlFont.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlFont.h"

#include "rt4/Font.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/HudFilter.h"
#include "rt4/GlSprite.h"
#include "rt4/IntUtils.h"
#include "rt4/Sprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlFont ----------------------------------------------------------------

jvm::Ref<GlSprite> GlFont::masked;

// client!mb.<init> ([B[I[I[I[I[[B)V
GlFont::GlFont(jvm::JArray<jbyte> bytes, jvm::JArray<jint> xOffsets, jvm::JArray<jint> yOffsets, jvm::JArray<jint> innerWidths, jvm::JArray<jint> innerHeights, jvm::JArray<jvm::JArray<jbyte> > pixels) : Font(bytes, xOffsets, yOffsets, innerWidths, innerHeights) {
    this->createTexture(pixels);
    this->createLists();
}

GlFont::~GlFont() {
    GlFont::finalize();   // Java ran finalize() when the object became unreachable
}

// client!dj.a ()V
void GlFont::clearLineMask() {
    GlFont::masked = nullptr;
}

// client!dj.a (Lclient!cf;)V
void GlFont::setLineMask(jvm::Ref<GlSprite> sprite) {
    if (sprite->height != GlRaster::clipBottom - GlRaster::clipTop) {
        throw jvm::IllegalArgumentException();
    }
    GlFont::masked = sprite;
}

// client!mb.finalize ()V
void GlFont::finalize() {
    if (this->textureId != -1) {
        GlCleaner::deleteTexture2d(this->textureId, this->size, this->contextId);
        this->textureId = -1;
        this->size = 0;
    }
    if (this->listIds != nullptr) {
        for (jint i = 0; i < this->listIds.length(); i++) {
            GlCleaner::deleteList(this->listIds[i], this->contextId);
        }
        this->listIds = nullptr;
    }
    (void)0;
}

// client!mb.a (IIIIIIZ)V
void GlFont::renderGlyph(jint glyph, jint x, jint y, jint width, jint height, jint color) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl;
    if (GlFont::masked == nullptr) {
        GlRenderer::begin2DModulate();
        gl = GlRenderer::gl;
        GlRenderer::setTextureId(this->textureId);
        const jint cell = this->powerOfTwoSize / 16;
        const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, this->spriteInnerWidths[glyph], this->spriteInnerHeights[glyph], HudFilter::Sharp::TINT);
        gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
        gl->glTranslatef((jfloat)x, (jfloat)(GlRenderer::canvasHeight - y), 0.0f);
        gl->glCallList(this->listIds[glyph]);
        gl->glLoadIdentity();
        return;
    }
    GlRenderer::begin2DModulate();
    gl = GlRenderer::gl;
    gl->glColor3ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color);
    gl->glTranslatef((jfloat)x, (jfloat)(GlRenderer::canvasHeight - y), 0.0f);
    jfloat s0 = (jfloat)(glyph % 16) / 16.0f;
    jfloat t0 = (jfloat)(glyph / 16) / 16.0f;
    jfloat s1 = s0 + (jfloat)this->spriteInnerWidths[glyph] / (jfloat)this->powerOfTwoSize;
    jfloat t1 = t0 + (jfloat)this->spriteInnerHeights[glyph] / (jfloat)this->powerOfTwoSize;
    GlRenderer::setTextureId(this->textureId);
    const jint cell = this->powerOfTwoSize / 16;
    const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, this->spriteInnerWidths[glyph], this->spriteInnerHeights[glyph], HudFilter::Sharp::TINT | HudFilter::Sharp::MASK);
    jvm::Ref<GlSprite> mask = GlFont::masked;
    gl->glActiveTexture(33985);
    gl->glEnable(3553);
    gl->glBindTexture(3553, mask->textureId);
    gl->glTexEnvi(8960, 34161, 7681);
    gl->glTexEnvi(8960, 34176, 34168);
    jfloat maskX0 = (jfloat)(x - GlRaster::clipLeft) / (jfloat)mask->powerOfTwoWidth;
    jfloat maskY0 = (jfloat)(y - GlRaster::clipTop) / (jfloat)mask->powerOfTwoHeight;
    jfloat maskX1 = (jfloat)(x + width - GlRaster::clipLeft) / (jfloat)mask->powerOfTwoWidth;
    jfloat maskY1 = (jfloat)(y + height - GlRaster::clipTop) / (jfloat)mask->powerOfTwoHeight;
    gl->glBegin(6);
    gl->glMultiTexCoord2f(33985, maskX1, maskY0);
    gl->glTexCoord2f(s1, t0);
    gl->glVertex2f((jfloat)this->spriteInnerWidths[glyph], 0.0f);
    gl->glMultiTexCoord2f(33985, maskX0, maskY0);
    gl->glTexCoord2f(s0, t0);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glMultiTexCoord2f(33985, maskX0, maskY1);
    gl->glTexCoord2f(s0, t1);
    gl->glVertex2f(0.0f, (jfloat)(-this->spriteInnerHeights[glyph]));
    gl->glMultiTexCoord2f(33985, maskX1, maskY1);
    gl->glTexCoord2f(s1, t1);
    gl->glVertex2f((jfloat)this->spriteInnerWidths[glyph], (jfloat)(-this->spriteInnerHeights[glyph]));
    gl->glEnd();
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glDisable(3553);
    gl->glActiveTexture(33984);
    gl->glLoadIdentity();
}

// client!mb.a (IIIIIIIZ)V
void GlFont::renderGlyphTransparent(jint glyph, jint x, jint y, jint width, jint height, jint color, jint alpha) {
    GlRenderer::begin2DModulate();
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    const jint cell = this->powerOfTwoSize / 16;
    const HudFilter filter(glyph % 16 * cell, glyph / 16 * cell, this->spriteInnerWidths[glyph], this->spriteInnerHeights[glyph], HudFilter::Sharp::TINT);
    gl->glColor4ub((jbyte)(color >> 16), (jbyte)(color >> 8), (jbyte)color, alpha > 255 ? (jbyte)-1 : (jbyte)alpha);
    gl->glTranslatef((jfloat)x, (jfloat)(GlRenderer::canvasHeight - y), 0.0f);
    gl->glCallList(this->listIds[glyph]);
    gl->glLoadIdentity();
}

// client!mb.b ()V
void GlFont::createLists() {
    if (this->listIds != nullptr) {
        return;
    }
    this->listIds = jvm::JArray<jint>(256);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    for (jint i = 0; i < 256; i++) {
        jfloat s0 = (jfloat)(i % 16) / 16.0f;
        jfloat t0 = (jfloat)(i / 16) / 16.0f;
        jfloat s1 = s0 + (jfloat)this->spriteInnerWidths[i] / (jfloat)this->powerOfTwoSize;
        jfloat t1 = t0 + (jfloat)this->spriteInnerHeights[i] / (jfloat)this->powerOfTwoSize;
        this->listIds[i] = gl->glGenLists(1);
        gl->glNewList(this->listIds[i], 4864);
        gl->glBegin(6);
        gl->glTexCoord2f(s1, t0);
        gl->glVertex2f((jfloat)this->spriteInnerWidths[i], 0.0f);
        gl->glTexCoord2f(s0, t0);
        gl->glVertex2f(0.0f, 0.0f);
        gl->glTexCoord2f(s0, t1);
        gl->glVertex2f(0.0f, (jfloat)(-this->spriteInnerHeights[i]));
        gl->glTexCoord2f(s1, t1);
        gl->glVertex2f((jfloat)this->spriteInnerWidths[i], (jfloat)(-this->spriteInnerHeights[i]));
        gl->glEnd();
        gl->glEndList();
    }
    this->contextId = GlCleaner::contextId;
}

// client!mb.a ([[B)V
void GlFont::createTexture(jvm::JArray<jvm::JArray<jbyte> > pixels) {
    if (this->textureId != -1) {
        return;
    }
    this->powerOfTwoSize = 0;
    for (jint i = 0; i < 256; i++) {
        if (this->spriteInnerHeights[i] > this->powerOfTwoSize) {
            this->powerOfTwoSize = this->spriteInnerHeights[i];
        }
        if (this->spriteInnerWidths[i] > this->powerOfTwoSize) {
            this->powerOfTwoSize = this->spriteInnerWidths[i];
        }
    }
    this->powerOfTwoSize *= 16;
    this->powerOfTwoSize = IntUtils::clp2(this->powerOfTwoSize);
    jint glyphSize = this->powerOfTwoSize / 16;
    jvm::JArray<jbyte> dest = jvm::JArray<jbyte>(this->powerOfTwoSize * this->powerOfTwoSize * 2);
    for (jint i = 0; i < 256; i++) {
        jint s = i % 16 * glyphSize;
        jint t = i / 16 * glyphSize;
        jint destIndex = (t * this->powerOfTwoSize + s) * 2;
        jint srcIndex = 0;
        jint height = this->spriteInnerHeights[i];
        jint width = this->spriteInnerWidths[i];
        jvm::JArray<jbyte> src = pixels[i];
        for (jint y = 0; y < height; y++) {
            for (jint x = 0; x < width; x++) {
                if (src[srcIndex++] == 0) {
                    destIndex += 2;
                } else {
                    dest[destIndex++] = (jbyte)-1;
                    dest[destIndex++] = (jbyte)-1;
                }
            }
            destIndex += (this->powerOfTwoSize - width) * 2;
        }
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(dest);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->textureId == -1) {
        jvm::JArray<jint> temp = jvm::JArray<jint>(1);
        gl->glGenTextures(1, temp, 0);
        this->textureId = temp[0];
        this->contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(this->textureId);
    gl->glTexImage2D(3553, 0, 6410, this->powerOfTwoSize, this->powerOfTwoSize, 0, 6410, 5121, jvm::Ref<jext::java_nio_Buffer>(buffer));
    GlCleaner::onCard2d += buffer->limit() - this->size;
    this->size = buffer->limit();
    gl->glTexParameteri(3553, 10241, 9728);
    gl->glTexParameteri(3553, 10240, 9728);
}


} // namespace rt4
