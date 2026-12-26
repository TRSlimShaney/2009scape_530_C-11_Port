#include "graphics/GlIndexedSprite.h"

#include "core/IntUtils.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/HudFilter.h"
#include "graphics/IndexedSprite.h"
#include "platform/OpenGL.h"

namespace rt4 {

GlIndexedSprite::GlIndexedSprite(int innerWidth, int innerHeight, int offsetX, int offsetY, int width, int height, Array<int8_t> pixels, Array<int> palette) {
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

void GlIndexedSprite::uploadPixels(Array<int8_t> pixels, Array<int> palette) {
    powerOfTwoWidth = ints::roundUpToPowerOf2(width);
    powerOfTwoHeight = ints::roundUpToPowerOf2(height);
    Array<int8_t> rgba = Array<int8_t>(powerOfTwoWidth * powerOfTwoHeight * 4);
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
    if (textureId == -1) {
        textureId = platform::OpenGl::newTexture();
        contextId = GlCleaner::contextId;
    }
    GlRenderer::setTextureId(textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, powerOfTwoWidth, powerOfTwoHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    GlCleaner::onCard2d += rgba.length() - textureDataSize;
    textureDataSize = rgba.length();
}

void GlIndexedSprite::renderAlpha(int x, int y, int alpha) {
    GlRenderer::begin2DModulateAlt();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    GlRenderer::setTextureId(textureId);
    setNearestFilter();
    const HudFilter filter(0, 0, width, height, HudFilter::Sharp::TINT);
    glColor4f(1.0f, 1.0f, 1.0f, (float)alpha / 256.0f);
    glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
}

void GlIndexedSprite::setNearestFilter() {
    if (filterMode != 1) {
        filterMode = 1;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
}

void GlIndexedSprite::renderTransparent(int x, int y) {
    GlRenderer::begin2DReplace();
    int drawX = x + xOffset;
    int drawY = y + yOffset;
    GlRenderer::setTextureId(textureId);
    setNearestFilter();
    const HudFilter filter(0, 0, width, height, 0);
    glTranslatef((float)drawX, (float)(GlRenderer::canvasHeight - drawY), 0.0f);
    glCallList(displayListId);
    glLoadIdentity();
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
}

void GlIndexedSprite::compileDisplayList() {
    float maxU = (float)width / (float)powerOfTwoWidth;
    float maxV = (float)height / (float)powerOfTwoHeight;
    if (displayListId == -1) {
        displayListId = glGenLists(1);
        contextId = GlCleaner::contextId;
    }
    glNewList(displayListId, GL_COMPILE);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(maxU, 0.0f);
    glVertex2f((float)width, 0.0f);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(0.0f, 0.0f);
    glTexCoord2f(0.0f, maxV);
    glVertex2f(0.0f, (float)(-height));
    glTexCoord2f(maxU, maxV);
    glVertex2f((float)width, (float)(-height));
    glEnd();
    glEndList();
}

} // namespace rt4
