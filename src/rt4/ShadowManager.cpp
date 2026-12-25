#include "rt4/ShadowManager.h"

#include "rt4/FogManager.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/MaterialManager.h"
#include "rt4/Shadow.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/Sprites.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<SoftwareIndexedSprite> ShadowManager::shadowMapImage;
jvm::JArray<jvm::JArray<jvm::Ref<Shadow> > > ShadowManager::shadows;
int ShadowManager::gridRows;
int ShadowManager::gridColumns;

ShadowManager::ShadowManager() {
}

ShadowManager::~ShadowManager() {
}

void ShadowManager::addShadowSprite(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y) {
    x += src->xOffset;
    y += src->yOffset;
    int destOff = x + y * dest->width;
    int srcOff = 0;
    int height = src->height;
    int width = src->width;
    int destRowPad = dest->width - width;
    int srcRowPad = 0;
    int clip = 0;
    if (y <= 0) {
        clip = 1 - y;
        height -= clip;
        srcOff = clip * width;
        destOff += clip * dest->width;
        y = 1;
    }
    if (y + height >= dest->height) {
        clip = y + height + 1 - dest->height;
        height -= clip;
    }
    if (x <= 0) {
        clip = 1 - x;
        width -= clip;
        srcOff += clip;
        destOff += clip;
        srcRowPad = clip;
        destRowPad += clip;
        x = 1;
    }
    if (x + width >= dest->width) {
        clip = x + width + 1 - dest->width;
        width -= clip;
        srcRowPad += clip;
        destRowPad += clip;
    }
    if (width > 0 && height > 0) {
        addPixels(dest->pixels, src->pixels, srcOff, destOff, width, height, destRowPad, srcRowPad);
        markDirtyRegion(x, y, width, height);
    }
}

void ShadowManager::subtractPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad) {
    int quads = -(width >> 2);
    int remainder = -(width & 0x3);
    for (int row = -height; row < 0; row++) {
        int q = 0;
        int idx = 0;
        for (q = quads; q < 0; q++) {
            idx = destOff++;
            dest[idx] -= src[srcOff++];
            int idx2 = destOff++;
            dest[idx2] -= src[srcOff++];
            int idx3 = destOff++;
            dest[idx3] -= src[srcOff++];
            int idx4 = destOff++;
            dest[idx4] -= src[srcOff++];
        }
        for (q = remainder; q < 0; q++) {
            idx = destOff++;
            dest[idx] -= src[srcOff++];
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

void ShadowManager::markDirtyRegion(int x, int y, int width, int height) {
    int startCol = (x - 1) >> 7;
    int endCol = (x + width - 1 - 1) >> 7;
    int startRow = (y - 1) >> 7;
    int endRow = (y + height - 1 - 1) >> 7;
    for (int col = startCol; col <= endCol; col++) {
        for (int row = startRow; row <= endRow; row++) {
            shadows[col][row]->outputToSprite = true;
        }
    }
}

void ShadowManager::addFloorShadow(int shape, int orientation, bool flag1, bool flag2, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW) {
    if ((flag1 && flag2) || ((flag1 && shape == 1) || (flag2 && shape == 0))) {
        return;
    }
    int fineX = tileX << 7;
    int avgHeight = (heightSW + heightSE + heightNE + heightNW) >> 2;
    int fineY = tileY << 7;
    int shadowX = (fineX - ((avgHeight * FogManager::lightX) >> 8)) >> 3;
    int shadowY = (fineY - ((avgHeight * FogManager::lightZ) >> 8)) >> 3;
    if (shape != 0 && shape != 1 && (flag1 || flag2)) {
        addRotatedFloorShadow(Sprites::floorShadows[shape], shadowMapImage, shadowX + 1, shadowY + 1, orientation, flag1);
    } else {
        addShadowSprite(Sprites::floorShadows[1], shadowMapImage, shadowX + 1, shadowY + 1);
    }
}

void ShadowManager::renderShadowMapGL(int centerX, int centerY, int radius, int unused, jvm::JArray<jvm::JArray<bool> > visibility, jvm::JArray<jvm::JArray<int> > heightmap) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureCombineRgbMode(1);
    GlRenderer::setTextureCombineAlphaMode(1);
    GlRenderer::resetTextureMatrix();
    GlRenderer::setLightingEnabled(false);
    MaterialManager::setMaterial(0, 0);
    gl->glDepthMask(false);
    for (int col = 0; col < gridColumns; col++) {
        for (int row = 0; row < gridRows; row++) {
            {
                for (int tileX = col * 8; tileX < col * 8 + 8; tileX++) {
                    if (tileX - centerX >= -radius && tileX - centerX <= radius) {
                        for (int tileY = row * 8; tileY < row * 8 + 8; tileY++) {
                            if (tileY - centerY >= -radius && tileY - centerY <= radius && visibility[tileX + radius - centerX][tileY + radius - centerY]) {
                                jvm::Ref<Shadow> shadow = shadows[col][row];
                                if (shadow->outputToSprite) {
                                    shadow->updateShadowTexture(shadowMapImage, col, row);
                                    shadow->outputToSprite = false;
                                }
                                gl->glPushMatrix();
                                gl->glTranslatef((float)(col * 1024), 0.0f, (float)(row * 1024));
                                shadow->renderShadow();
                                gl->glPopMatrix();
                                goto nextRow_continue1;
                            }
                        }
                    }
                }
            }
            nextRow_continue1:;
        }
    }
    gl->glEnableClientState(32886);
    gl->glDepthMask(true);
    GlRenderer::restoreLighting();
}

bool ShadowManager::hasShadowPixel(jvm::JArray<int8_t> pixels, int offset, int width, int height, int rowPad) {
    int align = width % 8;
    int alignPad = 0;
    if (align == 0) {
        alignPad = 0;
    } else {
        alignPad = 8 - align;
    }
    int rowQuads = -((height + 8 - 1) / 8);
    int colQuads = -((width + 8 - 1) / 8);
    for (int row = rowQuads; row < 0; row++) {
        for (int col = colQuads; col < 0; col++) {
            if (pixels[offset] == 0) {
                return true;
            }
            offset += 8;
        }
        offset -= alignPad;
        if (pixels[offset - 1] == 0) {
            return true;
        }
        offset += rowPad;
    }
    return false;
}

bool ShadowManager::testSpriteOverlap(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y) {
    x += src->xOffset;
    y += src->yOffset;
    int destOff = x + y * dest->width;
    int height = src->height;
    int width = src->width;
    int destRowPad = dest->width - width;
    int clip = 0;
    if (y <= 0) {
        clip = 1 - y;
        height -= clip;
        destOff += clip * dest->width;
        y = 1;
    }
    if (y + height >= dest->height) {
        clip = y + height + 1 - dest->height;
        height -= clip;
    }
    if (x <= 0) {
        clip = 1 - x;
        width -= clip;
        destOff += clip;
        destRowPad += clip;
        x = 1;
    }
    if (x + width >= dest->width) {
        clip = x + width + 1 - dest->width;
        width -= clip;
        destRowPad += clip;
    }
    if (width > 0 && height > 0) {
        destRowPad += dest->width * 7;
        markDirtyRegion(x, y, width, height);
        return hasShadowPixel(dest->pixels, destOff, width, height, destRowPad);
    } else {
        return false;
    }
}

void ShadowManager::init() {
    gridColumns = 13;
    gridRows = 13;
    shadowMapImage = jvm::jnew<SoftwareIndexedSprite>(gridColumns * 128 + 2, gridRows * 128 + 2, 0);
    shadows = jvm::newArray2D<jvm::Ref<Shadow>>(gridColumns, gridRows);
    for (int col = 0; col < gridColumns; col++) {
        for (int row = 0; row < gridRows; row++) {
            shadows[col][row] = jvm::jnew<Shadow>();
        }
    }
}

void ShadowManager::removeShadowSprite(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y) {
    x += src->xOffset;
    y += src->yOffset;
    int destOff = x + y * dest->width;
    int srcOff = 0;
    int height = src->height;
    int width = src->width;
    int destRowPad = dest->width - width;
    int srcRowPad = 0;
    int clip = 0;
    if (y <= 0) {
        clip = 1 - y;
        height -= clip;
        srcOff = clip * width;
        destOff += clip * dest->width;
        y = 1;
    }
    if (y + height >= dest->height) {
        clip = y + height + 1 - dest->height;
        height -= clip;
    }
    if (x <= 0) {
        clip = 1 - x;
        width -= clip;
        srcOff += clip;
        destOff += clip;
        srcRowPad = clip;
        destRowPad += clip;
        x = 1;
    }
    if (x + width >= dest->width) {
        clip = x + width + 1 - dest->width;
        width -= clip;
        srcRowPad += clip;
        destRowPad += clip;
    }
    if (width > 0 && height > 0) {
        subtractPixels(dest->pixels, src->pixels, srcOff, destOff, width, height, destRowPad, srcRowPad);
        markDirtyRegion(x, y, width, height);
    }
}

void ShadowManager::destroy() {
    shadowMapImage = nullptr;
    Sprites::floorShadows = nullptr;
    shadows = nullptr;
}

void ShadowManager::addPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad) {
    int quads = -(width >> 2);
    int remainder = -(width & 0x3);
    for (int row = -height; row < 0; row++) {
        int q = 0;
        int idx = 0;
        for (q = quads; q < 0; q++) {
            idx = destOff++;
            dest[idx] += src[srcOff++];
            int idx2 = destOff++;
            dest[idx2] += src[srcOff++];
            int idx3 = destOff++;
            dest[idx3] += src[srcOff++];
            int idx4 = destOff++;
            dest[idx4] += src[srcOff++];
        }
        for (q = remainder; q < 0; q++) {
            idx = destOff++;
            dest[idx] += src[srcOff++];
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

void ShadowManager::subtractRotatedPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int destRowPad, int srcStride, int srcRowPad) {
    for (int row = -16; row < 0; row++) {
        for (int q = -4; q < 0; q++) {
            int idx = destOff++;
            dest[idx] = (int8_t)(dest[idx] + 1 - src[srcOff]);
            srcOff += srcStride;
            int idx2 = destOff++;
            dest[idx2] = (int8_t)(dest[idx2] + 1 - src[srcOff]);
            srcOff += srcStride;
            int idx3 = destOff++;
            dest[idx3] = (int8_t)(dest[idx3] + 1 - src[srcOff]);
            srcOff += srcStride;
            int idx4 = destOff++;
            dest[idx4] = (int8_t)(dest[idx4] + 1 - src[srcOff]);
            srcOff += srcStride;
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

void ShadowManager::removeObjectShadow(jvm::Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ) {
    if (sprite != nullptr) {
        int shadowX = (fineX - ((height * FogManager::lightX) >> 8)) >> 3;
        int shadowZ = (fineZ - ((height * FogManager::lightZ) >> 8)) >> 3;
        removeShadowSprite(sprite, shadowMapImage, shadowX + 1, shadowZ + 1);
    }
}

void ShadowManager::addRotatedPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int destRowPad, int srcStride, int srcRowPad) {
    for (int row = -16; row < 0; row++) {
        for (int q = -4; q < 0; q++) {
            int idx = destOff++;
            dest[idx] += src[srcOff];
            srcOff += srcStride;
            int idx2 = destOff++;
            dest[idx2] += src[srcOff];
            srcOff += srcStride;
            int idx3 = destOff++;
            dest[idx3] += src[srcOff];
            srcOff += srcStride;
            int idx4 = destOff++;
            dest[idx4] += src[srcOff];
            srcOff += srcStride;
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

bool ShadowManager::isObjectInShadow(jvm::Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ) {
    if (sprite == nullptr) {
        return false;
    } else {
        int shadowX = (fineX - ((height * FogManager::lightX) >> 8)) >> 3;
        int shadowZ = (fineZ - ((height * FogManager::lightZ) >> 8)) >> 3;
        return testSpriteOverlap(sprite, shadowMapImage, shadowX + 1, shadowZ + 1);
    }
}

void ShadowManager::addRotatedFloorShadow(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y, int rotation, bool subtract) {
    if ((x <= 0) || (y <= 0) || (x + 16 >= dest->width) || (y + 16 >= dest->height)) {
        return;
    }
    int destOff = x + y * dest->width;
    int destRowPad = dest->width - 16;
    int16_t srcStart = 0;
    int8_t srcStride = 0;
    int16_t srcRowPad = 0;
    if (rotation == 0) {
        srcStart = (int16_t)240;
        srcStride = (int8_t)1;
        srcRowPad = (int16_t)-32;
    } else if (rotation == 1) {
        srcStart = (int16_t)255;
        srcStride = (int8_t)-16;
        srcRowPad = (int16_t)255;
    } else if (rotation == 2) {
        srcStart = (int16_t)15;
        srcStride = (int8_t)-1;
        srcRowPad = (int16_t)32;
    } else {
        srcStart = (int16_t)0;
        srcStride = (int8_t)16;
        srcRowPad = (int16_t)-255;
    }
    if (subtract) {
        subtractRotatedPixels(dest->pixels, src->pixels, (int)srcStart, destOff, destRowPad, (int)srcStride, (int)srcRowPad);
    } else {
        addRotatedPixels(dest->pixels, src->pixels, (int)srcStart, destOff, destRowPad, (int)srcStride, (int)srcRowPad);
    }
    markDirtyRegion(x, y, 16, 16);
}

void ShadowManager::addObjectShadow(jvm::Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ) {
    if (sprite != nullptr) {
        int shadowX = (fineX - ((height * FogManager::lightX) >> 8)) >> 3;
        int shadowZ = (fineZ - ((height * FogManager::lightZ) >> 8)) >> 3;
        addShadowSprite(sprite, shadowMapImage, shadowX + 1, shadowZ + 1);
    }
}

} // namespace rt4
