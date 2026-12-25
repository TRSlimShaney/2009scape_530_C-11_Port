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

GlIndexedSprite::GlIndexedSprite(int innerWidth, int innerHeight, int offsetX, int offsetY, int width, int height, jvm::JArray<int8_t> pixels, jvm::JArray<int> palette) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    xOffset = offsetX;
    yOffset = offsetY;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
    pallet = palette;
    uploadPixels(pixels, palette);
    compileDisplayList();
}

GlIndexedSprite::~GlIndexedSprite() {
    GlIndexedSprite::finalize();   // Java ran finalize() when the object became unreachable
}

void GlIndexedSprite::uploadPixels(jvm::JArray<int8_t> pixels, jvm::JArray<int> palette) {
    powerOfTwoWidth = IntUtils::clp2(width);
    powerOfTwoHeight = IntUtils::clp2(height);
    jvm::JArray<int8_t> rgba = jvm::JArray<int8_t>(powerOfTwoWidth * powerOfTwoHeight * 4);
    int destIdx = 0;
    int srcIdx = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int8_t paletteIdx = pixels[srcIdx++];
            if (paletteIdx == 0) {
                destIdx += 4;
            } else {
                int color = palette[paletteIdx];
                rgba[destIdx++] = (int8_t)(color >> 16);
                rgba[destIdx++] = (int8_t)(color >> 8);
                rgba[destIdx++] = (int8_t)color;
                rgba[destIdx++] = (int8_t)-1;
            }
        }
        destIdx += (powerOfTwoWidth - width) * 4;
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buf = jext::java_nio_ByteBuffer::wrap(rgba);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (textureId == -1) {
        jvm::JArray<int> texIds = jvm::JArray<int>(1);
        gl->glGenTextures(1, texIds, 0);
        textureId = texIds[0];
        contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(textureId);
    gl->glTexImage2D(3553, 0, 6408, powerOfTwoWidth, powerOfTwoHeight, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buf));
    GlCleaner::onCard2d += buf->limit() - textureDataSize;
    textureDataSize = buf->limit();
}

void GlIndexedSprite::renderAlpha(int x, int y, int alpha) {
    GlRenderer::begin2DModulateAlt();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setNearestFilter();
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TINT);
    gl->glColor4f(1.0f, 1.0f, 1.0f, (float)alpha / 256.0f);
    gl->glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlIndexedSprite::setNearestFilter() {
    if (filterMode != 1) {
        filterMode = 1;
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glTexParameteri(3553, 10241, 9728);
        gl->glTexParameteri(3553, 10240, 9728);
    }
}

void GlIndexedSprite::renderTransparent(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    setNearestFilter();
    const HudFilter filter(0, 0, width, height, 0);
    gl->glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    gl->glCallList(displayListId);
    gl->glLoadIdentity();
}

void GlIndexedSprite::finalize() {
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

void GlIndexedSprite::compileDisplayList() {
    float maxU = (float)width / (float)powerOfTwoWidth;
    float maxV = (float)height / (float)powerOfTwoHeight;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (displayListId == -1) {
        displayListId = gl->glGenLists(1);
        contextId = GlCleaner::contextId;
    }
    gl->glNewList(displayListId, 4864);
    gl->glBegin(6);
    gl->glTexCoord2f(maxU, 0.0f);
    gl->glVertex2f((float)width, 0.0f);
    gl->glTexCoord2f(0.0f, 0.0f);
    gl->glVertex2f(0.0f, 0.0f);
    gl->glTexCoord2f(0.0f, maxV);
    gl->glVertex2f(0.0f, (float)(-height));
    gl->glTexCoord2f(maxU, maxV);
    gl->glVertex2f((float)width, (float)(-height));
    gl->glEnd();
    gl->glEndList();
}

} // namespace rt4
