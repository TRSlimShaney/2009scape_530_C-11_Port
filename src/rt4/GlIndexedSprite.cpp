// rt4/GlIndexedSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlIndexedSprite.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/HudFilter.h"
#include "rt4/IndexedSprite.h"
#include "rt4/IntUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlIndexedSprite -------------------------------------------------------

// client!oh.<init> (IIIIII[B[I)V
GlIndexedSprite::GlIndexedSprite(jint innerWidth, jint innerHeight, jint offsetX, jint offsetY, jint width, jint height, jvm::JArray<jbyte> pixels, jvm::JArray<jint> palette) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = offsetX;
    this->yOffset = offsetY;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
    this->pallet = palette;
    this->uploadPixels(pixels, palette);
    this->compileDisplayList();
}

GlIndexedSprite::~GlIndexedSprite() {
    GlIndexedSprite::finalize();   // Java ran finalize() when the object became unreachable
}

// client!oh.a ([B[I)V
void GlIndexedSprite::uploadPixels(jvm::JArray<jbyte> pixels, jvm::JArray<jint> palette) {
    this->powerOfTwoWidth = IntUtils::clp2(this->width);
    this->powerOfTwoHeight = IntUtils::clp2(this->height);
    jvm::JArray<jbyte> rgba = jvm::JArray<jbyte>(this->powerOfTwoWidth * this->powerOfTwoHeight * 4);
    jint destIdx = 0;
    jint srcIdx = 0;
    for (jint y = 0; y < this->height; y++) {
        for (jint x = 0; x < this->width; x++) {
            jbyte paletteIdx = pixels[srcIdx++];
            if (paletteIdx == 0) {
                destIdx += 4;
            } else {
                jint color = palette[paletteIdx];
                rgba[destIdx++] = (jbyte)(color >> 16);
                rgba[destIdx++] = (jbyte)(color >> 8);
                rgba[destIdx++] = (jbyte)color;
                rgba[destIdx++] = (jbyte)-1;
            }
        }
        destIdx += (this->powerOfTwoWidth - this->width) * 4;
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buf = jext::java_nio_ByteBuffer::wrap(rgba);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->textureId == -1) {
        jvm::JArray<jint> texIds = jvm::JArray<jint>(1);
        gl->glGenTextures(1, texIds, 0);
        this->textureId = texIds[0];
        this->contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(this->textureId);
    gl->glTexImage2D(3553, 0, 6408, this->powerOfTwoWidth, this->powerOfTwoHeight, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buf));
    GlCleaner::onCard2d += buf->limit() - this->textureDataSize;
    this->textureDataSize = buf->limit();
}

// client!oh.a (III)V
void GlIndexedSprite::renderAlpha(jint x, jint y, jint alpha) {
    GlRenderer::begin2DModulateAlt();
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setNearestFilter();
    const HudFilter filter(0, 0, this->width, this->height, HudFilter::Sharp::TINT);
    gl->glColor4f(1.0f, 1.0f, 1.0f, (jfloat)alpha / 256.0f);
    gl->glTranslatef((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!oh.b (I)V
void GlIndexedSprite::setNearestFilter() {
    if (this->filterMode != 1) {
        this->filterMode = 1;
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glTexParameteri(3553, 10241, 9728);
        gl->glTexParameteri(3553, 10240, 9728);
    }
}

// client!oh.a (II)V
void GlIndexedSprite::renderTransparent(jint x, jint y) {
    GlRenderer::begin2DReplace();
    jint drawX = x + this->xOffset;
    jint drawY = y + this->yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    this->setNearestFilter();
    const HudFilter filter(0, 0, this->width, this->height, 0);
    gl->glTranslatef((jfloat)drawX, (jfloat)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(this->displayListId);
    gl->glLoadIdentity();
}

// client!oh.finalize ()V
void GlIndexedSprite::finalize() {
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

// client!oh.a ()V
void GlIndexedSprite::compileDisplayList() {
    jfloat maxU = (jfloat)this->width / (jfloat)this->powerOfTwoWidth;
    jfloat maxV = (jfloat)this->height / (jfloat)this->powerOfTwoHeight;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->displayListId == -1) {
        this->displayListId = gl->glGenLists(1);
        this->contextId = GlCleaner::contextId;
    }
    gl->glNewList(this->displayListId, 4864);
    gl->glBegin(6);
    gl->glTexCoord2f(maxU, 0.0f);
    gl->glVertex2f((jfloat)this->width, 0.0f);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glTexCoord2f(0.0f, maxV);
    gl->glVertex2f(0.0f, (jfloat)(-this->height));
    gl->glTexCoord2f(maxU, maxV);
    gl->glVertex2f((jfloat)this->width, (jfloat)(-this->height));
    gl->glEnd();
    gl->glEndList();
}


} // namespace rt4
