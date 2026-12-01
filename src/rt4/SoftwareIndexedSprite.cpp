// rt4/SoftwareIndexedSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SoftwareIndexedSprite.h"

#include "rt4/IndexedSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftwareIndexedSprite -------------------------------------------------

// client!ek.<init> (IIIIII[B[I)V
SoftwareIndexedSprite::SoftwareIndexedSprite(jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jbyte> pixels, jvm::JArray<jint> pallet) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
    this->pallet = pallet;
}

// client!ek.<init> (III)V
SoftwareIndexedSprite::SoftwareIndexedSprite(jint width, jint height, jint palletSize) {
    this->innerWidth = this->width = width;
    this->innerHeight = this->height = height;
    this->xOffset = this->yOffset = 0;
    this->pixels = jvm::JArray<jbyte>(width * height);
    this->pallet = jvm::JArray<jint>(palletSize);
}

SoftwareIndexedSprite::~SoftwareIndexedSprite() {
}

// client!ek.a ([I[B[IIIIIIIIII)V
void SoftwareIndexedSprite::blitScaledIndexed(jvm::JArray<jint> dest, jvm::JArray<jbyte> src, jvm::JArray<jint> pallet, jint srcX, jint srcY, jint destOff, jint destRowPad, jint scaledWidth, jint scaledHeight, jint srcXStep, jint srcYStep, jint srcWidth) {
    jint srcXReset = srcX;
    for (jint row = -scaledHeight; row < 0; row++) {
        jint srcRowOff = (srcY >> 16) * srcWidth;
        for (jint col = -scaledWidth; col < 0; col++) {
            jbyte pixel = src[(srcX >> 16) + srcRowOff];
            if (pixel == 0) {
                destOff++;
            } else {
                dest[destOff++] = pallet[pixel & 0xFF];
            }
            srcX += srcXStep;
        }
        srcY += srcYStep;
        srcX = srcXReset;
        destOff += destRowPad;
    }
}

// client!ek.a ([I[B[IIIIIIII)V
void SoftwareIndexedSprite::blitIndexed(jvm::JArray<jint> dest, jvm::JArray<jbyte> src, jvm::JArray<jint> pallet, jint srcOff, jint destOff, jint width, jint height, jint destRowPad, jint srcRowPad) {
    jint quads = -(width >> 2);
    jint remainder = -(width & 0x3);
    for (jint row = -height; row < 0; row++) {
        jint q = 0;
        jbyte pixel = 0;
        for (q = quads; q < 0; q++) {
            pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                dest[destOff++] = pallet[pixel & 0xFF];
            }
            pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                dest[destOff++] = pallet[pixel & 0xFF];
            }
            pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                dest[destOff++] = pallet[pixel & 0xFF];
            }
            pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                dest[destOff++] = pallet[pixel & 0xFF];
            }
        }
        for (q = remainder; q < 0; q++) {
            pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                dest[destOff++] = pallet[pixel & 0xFF];
            }
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

// client!ek.a ([I[B[IIIIIIIIIII)V
void SoftwareIndexedSprite::blitScaledIndexedTinted(jvm::JArray<jint> dest, jvm::JArray<jbyte> src, jvm::JArray<jint> pallet, jint srcX, jint srcY, jint destOff, jint destRowPad, jint scaledWidth, jint scaledHeight, jint srcXStep, jint srcYStep, jint srcWidth, jint tint) {
    jint srcXReset = srcX;
    jint tintR = (tint >> 16) & 0xFF;
    jint tintG = (tint >> 8) & 0xFF;
    jint tintB = tint & 0xFF;
    for (jint row = -scaledHeight; row < 0; row++) {
        jint srcRowOff = (srcY >> 16) * srcWidth;
        for (jint col = -scaledWidth; col < 0; col++) {
            jbyte pixel = src[(srcX >> 16) + srcRowOff];
            if (pixel == 0) {
                destOff++;
            } else {
                jint color = pallet[pixel & 0xFF];
                jint r = (color >> 16) & 0xFF;
                jint g = (color >> 8) & 0xFF;
                jint b = color & 0xFF;
                dest[destOff++] = (((r * tintR) >> 8) << 16) + (((g * tintG) >> 8) << 8) + ((b * tintB) >> 8);
            }
            srcX += srcXStep;
        }
        srcY += srcYStep;
        srcX = srcXReset;
        destOff += destRowPad;
    }
}

// client!ek.b ([I[B[IIIIIIII)V
void SoftwareIndexedSprite::blitAlphaBlended(jvm::JArray<jint> dest, jvm::JArray<jbyte> src, jvm::JArray<jint> pallet, jint srcOff, jint destOff, jint width, jint height, jint destRowPad, jint srcRowPad, jint alpha) {
    jint invAlpha = 256 - alpha;
    for (jint row = -height; row < 0; row++) {
        for (jint col = -width; col < 0; col++) {
            jbyte pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                jint srcColor = pallet[pixel & 0xFF];
                jint destColor = dest[destOff];
                dest[destOff++] = ((((srcColor & 0xFF00FF) * alpha + (destColor & 0xFF00FF) * invAlpha) & -16711936) + (((srcColor & 0xFF00) * alpha + (destColor & 0xFF00) * invAlpha) & 0xFF0000)) >> 8;
            }
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

// client!ek.b (III)V
void SoftwareIndexedSprite::adjustPalette(jint redAdj, jint greenAdj, jint blueAdj) {
    for (jint i = 0; i < this->pallet.length(); i++) {
        jint r = (this->pallet[i] >> 16) & 0xFF;
        r += redAdj;
        if (r < 0) {
            r = 0;
        } else if (r > 255) {
            r = 255;
        }
        jint g = (this->pallet[i] >> 8) & 0xFF;
        g += greenAdj;
        if (g < 0) {
            g = 0;
        } else if (g > 255) {
            g = 255;
        }
        jint b = this->pallet[i] & 0xFF;
        b += blueAdj;
        if (b < 0) {
            b = 0;
        } else if (b > 255) {
            b = 255;
        }
        this->pallet[i] = (r << 16) + (g << 8) + b;
    }
}

// client!ek.a (IIIII)V
void SoftwareIndexedSprite::renderScaledTinted(jint x, jint y, jint scaledWidth, jint scaledHeight, jint tint) {
    jint spriteWidth = this->width;
    jint spriteHeight = this->height;
    jint srcX = 0;
    jint srcY = 0;
    jint innerW = this->innerWidth;
    jint innerH = this->innerHeight;
    jint srcXStep = jvm::idiv((innerW << 16), scaledWidth);
    jint srcYStep = jvm::idiv((innerH << 16), scaledHeight);
    jint clip = 0;
    if (this->xOffset > 0) {
        clip = jvm::idiv(((this->xOffset << 16) + srcXStep - 1), srcXStep);
        x += clip;
        srcX = clip * srcXStep - (this->xOffset << 16);
    }
    if (this->yOffset > 0) {
        clip = jvm::idiv(((this->yOffset << 16) + srcYStep - 1), srcYStep);
        y += clip;
        srcY = clip * srcYStep - (this->yOffset << 16);
    }
    if (spriteWidth < innerW) {
        scaledWidth = jvm::idiv(((spriteWidth << 16) + srcXStep - srcX - 1), srcXStep);
    }
    if (spriteHeight < innerH) {
        scaledHeight = jvm::idiv(((spriteHeight << 16) + srcYStep - srcY - 1), srcYStep);
    }
    clip = x + y * SoftwareRaster::width;
    jint destRowPad = SoftwareRaster::width - scaledWidth;
    if (y + scaledHeight > SoftwareRaster::clipBottom) {
        scaledHeight -= y + scaledHeight - SoftwareRaster::clipBottom;
    }
    jint clipped = 0;
    if (y < SoftwareRaster::clipTop) {
        clipped = SoftwareRaster::clipTop - y;
        scaledHeight -= clipped;
        clip += clipped * SoftwareRaster::width;
        srcY += srcYStep * clipped;
    }
    if (x + scaledWidth > SoftwareRaster::clipRight) {
        clipped = x + scaledWidth - SoftwareRaster::clipRight;
        scaledWidth -= clipped;
        destRowPad += clipped;
    }
    if (x < SoftwareRaster::clipLeft) {
        clipped = SoftwareRaster::clipLeft - x;
        scaledWidth -= clipped;
        clip += clipped;
        srcX += srcXStep * clipped;
        destRowPad += clipped;
    }
    SoftwareIndexedSprite::blitScaledIndexedTinted(SoftwareRaster::pixels, this->pixels, this->pallet, srcX, srcY, clip, destRowPad, scaledWidth, scaledHeight, srcXStep, srcYStep, spriteWidth, tint);
}

// client!ek.a ()V
void SoftwareIndexedSprite::clear() {
    jint i = 0;
    jint limit = this->pixels.length() - 7;
    while (i < limit) {
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
        this->pixels[i++] = (jbyte)0;
    }
    limit += 7;
    while (i < limit) {
        this->pixels[i++] = (jbyte)0;
    }
}

// client!ek.b ()V
void SoftwareIndexedSprite::flipVertical() {
    jvm::JArray<jbyte> rotated = jvm::JArray<jbyte>(this->width * this->height);
    jint destOff = 0;
    jint col = 0;
    for (col = 0; col < this->width; col++) {
        for (jint row = this->height - 1; row >= 0; row--) {
            rotated[destOff++] = this->pixels[col + row * this->width];
        }
    }
    this->pixels = rotated;
    col = this->yOffset;
    this->yOffset = this->xOffset;
    this->xOffset = this->innerHeight - this->height - col;
    col = this->height;
    this->height = this->width;
    this->width = col;
    col = this->innerHeight;
    this->innerHeight = this->innerWidth;
    this->innerWidth = col;
}

// client!ek.a (III)V
void SoftwareIndexedSprite::renderAlpha(jint x, jint y, jint alpha) {
    x += this->xOffset;
    y += this->yOffset;
    jint destOff = x + y * SoftwareRaster::width;
    jint srcOff = 0;
    jint height = this->height;
    jint width = this->width;
    jint destRowPad = SoftwareRaster::width - width;
    jint srcRowPad = 0;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        height -= clip;
        y = SoftwareRaster::clipTop;
        srcOff = clip * width;
        destOff += clip * SoftwareRaster::width;
    }
    if (y + height > SoftwareRaster::clipBottom) {
        height -= y + height - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        width -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff += clip;
        destOff += clip;
        srcRowPad = clip;
        destRowPad += clip;
    }
    if (x + width > SoftwareRaster::clipRight) {
        clip = x + width - SoftwareRaster::clipRight;
        width -= clip;
        srcRowPad += clip;
        destRowPad += clip;
    }
    if (width > 0 && height > 0) {
        SoftwareIndexedSprite::blitAlphaBlended(SoftwareRaster::pixels, this->pixels, this->pallet, srcOff, destOff, width, height, destRowPad, srcRowPad, alpha);
    }
}

// client!ek.c ()V
void SoftwareIndexedSprite::trim() {
    if (this->width == this->innerWidth && this->height == this->innerHeight) {
        return;
    }
    jvm::JArray<jbyte> trimmed = jvm::JArray<jbyte>(this->innerWidth * this->innerHeight);
    jint srcOff = 0;
    for (jint row = 0; row < this->height; row++) {
        for (jint col = 0; col < this->width; col++) {
            trimmed[col + this->xOffset + (row + this->yOffset) * this->innerWidth] = this->pixels[srcOff++];
        }
    }
    this->pixels = trimmed;
    this->width = this->innerWidth;
    this->height = this->innerHeight;
    this->xOffset = 0;
    this->yOffset = 0;
}

// client!ek.a (IIII)V
void SoftwareIndexedSprite::renderScaled(jint x, jint y, jint scaledWidth, jint scaledHeight) {
    jint spriteWidth = this->width;
    jint spriteHeight = this->height;
    jint srcX = 0;
    jint srcY = 0;
    jint innerW = this->innerWidth;
    jint innerH = this->innerHeight;
    jint srcXStep = jvm::idiv((innerW << 16), scaledWidth);
    jint srcYStep = jvm::idiv((innerH << 16), scaledHeight);
    jint clip = 0;
    if (this->xOffset > 0) {
        clip = jvm::idiv(((this->xOffset << 16) + srcXStep - 1), srcXStep);
        x += clip;
        srcX = clip * srcXStep - (this->xOffset << 16);
    }
    if (this->yOffset > 0) {
        clip = jvm::idiv(((this->yOffset << 16) + srcYStep - 1), srcYStep);
        y += clip;
        srcY = clip * srcYStep - (this->yOffset << 16);
    }
    if (spriteWidth < innerW) {
        scaledWidth = jvm::idiv(((spriteWidth << 16) + srcXStep - srcX - 1), srcXStep);
    }
    if (spriteHeight < innerH) {
        scaledHeight = jvm::idiv(((spriteHeight << 16) + srcYStep - srcY - 1), srcYStep);
    }
    clip = x + y * SoftwareRaster::width;
    jint destRowPad = SoftwareRaster::width - scaledWidth;
    if (y + scaledHeight > SoftwareRaster::clipBottom) {
        scaledHeight -= y + scaledHeight - SoftwareRaster::clipBottom;
    }
    jint clipped = 0;
    if (y < SoftwareRaster::clipTop) {
        clipped = SoftwareRaster::clipTop - y;
        scaledHeight -= clipped;
        clip += clipped * SoftwareRaster::width;
        srcY += srcYStep * clipped;
    }
    if (x + scaledWidth > SoftwareRaster::clipRight) {
        clipped = x + scaledWidth - SoftwareRaster::clipRight;
        scaledWidth -= clipped;
        destRowPad += clipped;
    }
    if (x < SoftwareRaster::clipLeft) {
        clipped = SoftwareRaster::clipLeft - x;
        scaledWidth -= clipped;
        clip += clipped;
        srcX += srcXStep * clipped;
        destRowPad += clipped;
    }
    SoftwareIndexedSprite::blitScaledIndexed(SoftwareRaster::pixels, this->pixels, this->pallet, srcX, srcY, clip, destRowPad, scaledWidth, scaledHeight, srcXStep, srcYStep, spriteWidth);
}

// client!ek.a (II)V
void SoftwareIndexedSprite::renderTransparent(jint x, jint y) {
    x += this->xOffset;
    y += this->yOffset;
    jint destOff = x + y * SoftwareRaster::width;
    jint srcOff = 0;
    jint height = this->height;
    jint width = this->width;
    jint destRowPad = SoftwareRaster::width - width;
    jint srcRowPad = 0;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        height -= clip;
        y = SoftwareRaster::clipTop;
        srcOff = clip * width;
        destOff += clip * SoftwareRaster::width;
    }
    if (y + height > SoftwareRaster::clipBottom) {
        height -= y + height - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        width -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff += clip;
        destOff += clip;
        srcRowPad = clip;
        destRowPad += clip;
    }
    if (x + width > SoftwareRaster::clipRight) {
        clip = x + width - SoftwareRaster::clipRight;
        width -= clip;
        srcRowPad += clip;
        destRowPad += clip;
    }
    if (width > 0 && height > 0) {
        SoftwareIndexedSprite::blitIndexed(SoftwareRaster::pixels, this->pixels, this->pallet, srcOff, destOff, width, height, destRowPad, srcRowPad);
    }
}


} // namespace rt4
