// rt4/ShadowManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- ShadowManager ---------------------------------------------------------

jvm::Ref<SoftwareIndexedSprite> ShadowManager::shadowMapImage;
jvm::JArray<jvm::JArray<jvm::Ref<Shadow> > > ShadowManager::shadows;
jint ShadowManager::gridRows;
jint ShadowManager::gridColumns;

ShadowManager::ShadowManager() {
}

ShadowManager::~ShadowManager() {
}

// client!tj.a (Lclient!ek;Lclient!ek;II)V
void ShadowManager::addShadowSprite(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, jint x, jint y) {
    x += src->xOffset;
    y += src->yOffset;
    jint destOff = x + y * dest->width;
    jint srcOff = 0;
    jint height = src->height;
    jint width = src->width;
    jint destRowPad = dest->width - width;
    jint srcRowPad = 0;
    jint clip = 0;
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
        ShadowManager::addPixels(dest->pixels, src->pixels, srcOff, destOff, width, height, destRowPad, srcRowPad);
        ShadowManager::markDirtyRegion(x, y, width, height);
    }
}

// client!tj.a ([B[BIIIIII)V
void ShadowManager::subtractPixels(jvm::JArray<jbyte> dest, jvm::JArray<jbyte> src, jint srcOff, jint destOff, jint width, jint height, jint destRowPad, jint srcRowPad) {
    jint quads = -(width >> 2);
    jint remainder = -(width & 0x3);
    for (jint row = -height; row < 0; row++) {
        jint q = 0;
        jint idx = 0;
        for (q = quads; q < 0; q++) {
            idx = destOff++;
            dest[idx] -= src[srcOff++];
            jint idx2 = destOff++;
            dest[idx2] -= src[srcOff++];
            jint idx3 = destOff++;
            dest[idx3] -= src[srcOff++];
            jint idx4 = destOff++;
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

// client!tj.a (IIII)V
void ShadowManager::markDirtyRegion(jint x, jint y, jint width, jint height) {
    jint startCol = (x - 1) >> 7;
    jint endCol = (x + width - 1 - 1) >> 7;
    jint startRow = (y - 1) >> 7;
    jint endRow = (y + height - 1 - 1) >> 7;
    for (jint col = startCol; col <= endCol; col++) {
        for (jint row = startRow; row <= endRow; row++) {
            ShadowManager::shadows[col][row]->outputToSprite = true;
        }
    }
}

// client!tj.a (IIZZIIIIII)V
void ShadowManager::addFloorShadow(jint shape, jint orientation, jboolean flag1, jboolean flag2, jint tileX, jint tileY, jint heightSW, jint heightSE, jint heightNE, jint heightNW) {
    if ((flag1 && flag2) || ((flag1 && shape == 1) || (flag2 && shape == 0))) {
        return;
    }
    jint fineX = tileX << 7;
    jint avgHeight = (heightSW + heightSE + heightNE + heightNW) >> 2;
    jint fineY = tileY << 7;
    jint shadowX = (fineX - ((avgHeight * FogManager::lightX) >> 8)) >> 3;
    jint shadowY = (fineY - ((avgHeight * FogManager::lightZ) >> 8)) >> 3;
    if (shape != 0 && shape != 1 && (flag1 || flag2)) {
        ShadowManager::addRotatedFloorShadow(Sprites::floorShadows[shape], ShadowManager::shadowMapImage, shadowX + 1, shadowY + 1, orientation, flag1);
    } else {
        ShadowManager::addShadowSprite(Sprites::floorShadows[1], ShadowManager::shadowMapImage, shadowX + 1, shadowY + 1);
    }
}

// client!tj.a (IIII[[Z[[I)V
void ShadowManager::renderShadowMapGL(jint centerX, jint centerY, jint radius, jint unused, jvm::JArray<jvm::JArray<jboolean> > visibility, jvm::JArray<jvm::JArray<jint> > heightmap) {
    RT4_NOT_PORTED("ShadowManager.renderShadowMapGL(int, int, int, int, boolean[][], int[][])");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureCombineRgbMode(1);
        GlRenderer.setTextureCombineAlphaMode(1);
        GlRenderer.resetTextureMatrix();
        GlRenderer.setLightingEnabled(false);
        MaterialManager.setMaterial(0, 0);
        gl.glDepthMask(false);
        for (int col = 0; col < gridColumns; col++) {
            nextRow:
            for (int row = 0; row < gridRows; row++) {
                for (int tileX = col * 8; tileX < col * 8 + 8; tileX++) {
                    if (tileX - centerX >= -radius && tileX - centerX <= radius) {
                        for (int tileY = row * 8; tileY < row * 8 + 8; tileY++) {
                            if (tileY - centerY >= -radius && tileY - centerY <= radius && visibility[tileX + radius - centerX][tileY + radius - centerY]) {
                                Shadow shadow = shadows[col][row];
                                if (shadow.outputToSprite) {
                                    shadow.updateShadowTexture(shadowMapImage, col, row);
                                    shadow.outputToSprite = false;
                                }
                                gl.glPushMatrix();
                                gl.glTranslatef((float) (col * 1024), 0.0F, (float) (row * 1024));
                                shadow.renderShadow();
                                gl.glPopMatrix();
                                continue nextRow;
                            }
                        }
                    }
                }
            }
        }
        gl.glEnableClientState(GL2.GL_COLOR_ARRAY);
        gl.glDepthMask(true);
        GlRenderer.restoreLighting();
    }
    */
}

// client!tj.a ([BIIIII)Z
jboolean ShadowManager::hasShadowPixel(jvm::JArray<jbyte> pixels, jint offset, jint width, jint height, jint rowPad) {
    jint align = width % 8;
    jint alignPad = 0;
    if (align == 0) {
        alignPad = 0;
    } else {
        alignPad = 8 - align;
    }
    jint rowQuads = -((height + 8 - 1) / 8);
    jint colQuads = -((width + 8 - 1) / 8);
    for (jint row = rowQuads; row < 0; row++) {
        for (jint col = colQuads; col < 0; col++) {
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

// client!tj.b (Lclient!ek;Lclient!ek;II)Z
jboolean ShadowManager::testSpriteOverlap(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, jint x, jint y) {
    x += src->xOffset;
    y += src->yOffset;
    jint destOff = x + y * dest->width;
    jint height = src->height;
    jint width = src->width;
    jint destRowPad = dest->width - width;
    jint clip = 0;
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
        ShadowManager::markDirtyRegion(x, y, width, height);
        return ShadowManager::hasShadowPixel(dest->pixels, destOff, width, height, destRowPad);
    } else {
        return false;
    }
}

// client!tj.a (II)V
void ShadowManager::init() {
    ShadowManager::gridColumns = 13;
    ShadowManager::gridRows = 13;
    ShadowManager::shadowMapImage = jvm::jnew<SoftwareIndexedSprite>(ShadowManager::gridColumns * 128 + 2, ShadowManager::gridRows * 128 + 2, 0);
    ShadowManager::shadows = jvm::newArray2D<jvm::Ref<Shadow>>(ShadowManager::gridColumns, ShadowManager::gridRows);
    for (jint col = 0; col < ShadowManager::gridColumns; col++) {
        for (jint row = 0; row < ShadowManager::gridRows; row++) {
            ShadowManager::shadows[col][row] = jvm::jnew<Shadow>();
        }
    }
}

// client!tj.c (Lclient!ek;Lclient!ek;II)V
void ShadowManager::removeShadowSprite(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, jint x, jint y) {
    x += src->xOffset;
    y += src->yOffset;
    jint destOff = x + y * dest->width;
    jint srcOff = 0;
    jint height = src->height;
    jint width = src->width;
    jint destRowPad = dest->width - width;
    jint srcRowPad = 0;
    jint clip = 0;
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
        ShadowManager::subtractPixels(dest->pixels, src->pixels, srcOff, destOff, width, height, destRowPad, srcRowPad);
        ShadowManager::markDirtyRegion(x, y, width, height);
    }
}

// client!tj.a ()V
void ShadowManager::destroy() {
    ShadowManager::shadowMapImage = nullptr;
    Sprites::floorShadows = nullptr;
    ShadowManager::shadows = nullptr;
}

// client!tj.b ([B[BIIIIII)V
void ShadowManager::addPixels(jvm::JArray<jbyte> dest, jvm::JArray<jbyte> src, jint srcOff, jint destOff, jint width, jint height, jint destRowPad, jint srcRowPad) {
    jint quads = -(width >> 2);
    jint remainder = -(width & 0x3);
    for (jint row = -height; row < 0; row++) {
        jint q = 0;
        jint idx = 0;
        for (q = quads; q < 0; q++) {
            idx = destOff++;
            dest[idx] += src[srcOff++];
            jint idx2 = destOff++;
            dest[idx2] += src[srcOff++];
            jint idx3 = destOff++;
            dest[idx3] += src[srcOff++];
            jint idx4 = destOff++;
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

// client!tj.a ([B[BIIIII)V
void ShadowManager::subtractRotatedPixels(jvm::JArray<jbyte> dest, jvm::JArray<jbyte> src, jint srcOff, jint destOff, jint destRowPad, jint srcStride, jint srcRowPad) {
    for (jint row = -16; row < 0; row++) {
        for (jint q = -4; q < 0; q++) {
            jint idx = destOff++;
            dest[idx] = (jbyte)(dest[idx] + 1 - src[srcOff]);
            srcOff += srcStride;
            jint idx2 = destOff++;
            dest[idx2] = (jbyte)(dest[idx2] + 1 - src[srcOff]);
            srcOff += srcStride;
            jint idx3 = destOff++;
            dest[idx3] = (jbyte)(dest[idx3] + 1 - src[srcOff]);
            srcOff += srcStride;
            jint idx4 = destOff++;
            dest[idx4] = (jbyte)(dest[idx4] + 1 - src[srcOff]);
            srcOff += srcStride;
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

// client!tj.a (Lclient!ek;III)V
void ShadowManager::removeObjectShadow(jvm::Ref<SoftwareIndexedSprite> sprite, jint fineX, jint height, jint fineZ) {
    if (sprite != nullptr) {
        jint shadowX = (fineX - ((height * FogManager::lightX) >> 8)) >> 3;
        jint shadowZ = (fineZ - ((height * FogManager::lightZ) >> 8)) >> 3;
        ShadowManager::removeShadowSprite(sprite, ShadowManager::shadowMapImage, shadowX + 1, shadowZ + 1);
    }
}

// client!tj.b ([B[BIIIII)V
void ShadowManager::addRotatedPixels(jvm::JArray<jbyte> dest, jvm::JArray<jbyte> src, jint srcOff, jint destOff, jint destRowPad, jint srcStride, jint srcRowPad) {
    for (jint row = -16; row < 0; row++) {
        for (jint q = -4; q < 0; q++) {
            jint idx = destOff++;
            dest[idx] += src[srcOff];
            srcOff += srcStride;
            jint idx2 = destOff++;
            dest[idx2] += src[srcOff];
            srcOff += srcStride;
            jint idx3 = destOff++;
            dest[idx3] += src[srcOff];
            srcOff += srcStride;
            jint idx4 = destOff++;
            dest[idx4] += src[srcOff];
            srcOff += srcStride;
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

// client!tj.b (Lclient!ek;III)Z
jboolean ShadowManager::isObjectInShadow(jvm::Ref<SoftwareIndexedSprite> sprite, jint fineX, jint height, jint fineZ) {
    if (sprite == nullptr) {
        return false;
    } else {
        jint shadowX = (fineX - ((height * FogManager::lightX) >> 8)) >> 3;
        jint shadowZ = (fineZ - ((height * FogManager::lightZ) >> 8)) >> 3;
        return ShadowManager::testSpriteOverlap(sprite, ShadowManager::shadowMapImage, shadowX + 1, shadowZ + 1);
    }
}

// client!tj.a (Lclient!ek;Lclient!ek;IIIZ)V
void ShadowManager::addRotatedFloorShadow(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, jint x, jint y, jint rotation, jboolean subtract) {
    if ((x <= 0) || (y <= 0) || (x + 16 >= dest->width) || (y + 16 >= dest->height)) {
        return;
    }
    jint destOff = x + y * dest->width;
    jint destRowPad = dest->width - 16;
    jshort srcStart = 0;
    jbyte srcStride = 0;
    jshort srcRowPad = 0;
    if (rotation == 0) {
        srcStart = (jshort)240;
        srcStride = (jbyte)1;
        srcRowPad = (jshort)-32;
    } else if (rotation == 1) {
        srcStart = (jshort)255;
        srcStride = (jbyte)-16;
        srcRowPad = (jshort)255;
    } else if (rotation == 2) {
        srcStart = (jshort)15;
        srcStride = (jbyte)-1;
        srcRowPad = (jshort)32;
    } else {
        srcStart = (jshort)0;
        srcStride = (jbyte)16;
        srcRowPad = (jshort)-255;
    }
    if (subtract) {
        ShadowManager::subtractRotatedPixels(dest->pixels, src->pixels, (jint)srcStart, destOff, destRowPad, (jint)srcStride, (jint)srcRowPad);
    } else {
        ShadowManager::addRotatedPixels(dest->pixels, src->pixels, (jint)srcStart, destOff, destRowPad, (jint)srcStride, (jint)srcRowPad);
    }
    ShadowManager::markDirtyRegion(x, y, 16, 16);
}

// client!tj.c (Lclient!ek;III)V
void ShadowManager::addObjectShadow(jvm::Ref<SoftwareIndexedSprite> sprite, jint fineX, jint height, jint fineZ) {
    if (sprite != nullptr) {
        jint shadowX = (fineX - ((height * FogManager::lightX) >> 8)) >> 3;
        jint shadowZ = (fineZ - ((height * FogManager::lightZ) >> 8)) >> 3;
        ShadowManager::addShadowSprite(sprite, ShadowManager::shadowMapImage, shadowX + 1, shadowZ + 1);
    }
}


} // namespace rt4
