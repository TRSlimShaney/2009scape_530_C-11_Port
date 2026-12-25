#include "rt4/SoftwareIndexedSprite.h"

#include "rt4/IndexedSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SoftwareIndexedSprite::SoftwareIndexedSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int8_t> pixels, jvm::JArray<int> pallet) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
    this->pallet = pallet;
}

SoftwareIndexedSprite::SoftwareIndexedSprite(int width, int height, int palletSize) {
    innerWidth = this->width = width;
    innerHeight = this->height = height;
    xOffset = yOffset = 0;
    pixels = jvm::JArray<int8_t>(width * height);
    pallet = jvm::JArray<int>(palletSize);
}

SoftwareIndexedSprite::~SoftwareIndexedSprite() {
}

void SoftwareIndexedSprite::blitScaledIndexed(jvm::JArray<int> dest, jvm::JArray<int8_t> src, jvm::JArray<int> pallet, int srcX, int srcY, int destOff, int destRowPad, int scaledWidth, int scaledHeight, int srcXStep, int srcYStep, int srcWidth) {
    int srcXReset = srcX;
    for (int row = -scaledHeight; row < 0; row++) {
        int srcRowOff = (srcY >> 16) * srcWidth;
        for (int col = -scaledWidth; col < 0; col++) {
            int8_t pixel = src[(srcX >> 16) + srcRowOff];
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

void SoftwareIndexedSprite::blitIndexed(jvm::JArray<int> dest, jvm::JArray<int8_t> src, jvm::JArray<int> pallet, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad) {
    int quads = -(width >> 2);
    int remainder = -(width & 0x3);
    for (int row = -height; row < 0; row++) {
        int q = 0;
        int8_t pixel = 0;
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

void SoftwareIndexedSprite::blitScaledIndexedTinted(jvm::JArray<int> dest, jvm::JArray<int8_t> src, jvm::JArray<int> pallet, int srcX, int srcY, int destOff, int destRowPad, int scaledWidth, int scaledHeight, int srcXStep, int srcYStep, int srcWidth, int tint) {
    int srcXReset = srcX;
    int tintR = (tint >> 16) & 0xFF;
    int tintG = (tint >> 8) & 0xFF;
    int tintB = tint & 0xFF;
    for (int row = -scaledHeight; row < 0; row++) {
        int srcRowOff = (srcY >> 16) * srcWidth;
        for (int col = -scaledWidth; col < 0; col++) {
            int8_t pixel = src[(srcX >> 16) + srcRowOff];
            if (pixel == 0) {
                destOff++;
            } else {
                int color = pallet[pixel & 0xFF];
                int r = (color >> 16) & 0xFF;
                int g = (color >> 8) & 0xFF;
                int b = color & 0xFF;
                dest[destOff++] = (((r * tintR) >> 8) << 16) + (((g * tintG) >> 8) << 8) + ((b * tintB) >> 8);
            }
            srcX += srcXStep;
        }
        srcY += srcYStep;
        srcX = srcXReset;
        destOff += destRowPad;
    }
}

void SoftwareIndexedSprite::blitAlphaBlended(jvm::JArray<int> dest, jvm::JArray<int8_t> src, jvm::JArray<int> pallet, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad, int alpha) {
    int invAlpha = 256 - alpha;
    for (int row = -height; row < 0; row++) {
        for (int col = -width; col < 0; col++) {
            int8_t pixel = src[srcOff++];
            if (pixel == 0) {
                destOff++;
            } else {
                int srcColor = pallet[pixel & 0xFF];
                int destColor = dest[destOff];
                dest[destOff++] = ((((srcColor & 0xFF00FF) * alpha + (destColor & 0xFF00FF) * invAlpha) & -16711936) + (((srcColor & 0xFF00) * alpha + (destColor & 0xFF00) * invAlpha) & 0xFF0000)) >> 8;
            }
        }
        destOff += destRowPad;
        srcOff += srcRowPad;
    }
}

void SoftwareIndexedSprite::adjustPalette(int redAdj, int greenAdj, int blueAdj) {
    for (int i = 0; i < pallet.length(); i++) {
        int r = (pallet[i] >> 16) & 0xFF;
        r += redAdj;
        if (r < 0) {
            r = 0;
        } else if (r > 255) {
            r = 255;
        }
        int g = (pallet[i] >> 8) & 0xFF;
        g += greenAdj;
        if (g < 0) {
            g = 0;
        } else if (g > 255) {
            g = 255;
        }
        int b = pallet[i] & 0xFF;
        b += blueAdj;
        if (b < 0) {
            b = 0;
        } else if (b > 255) {
            b = 255;
        }
        pallet[i] = (r << 16) + (g << 8) + b;
    }
}

void SoftwareIndexedSprite::renderScaledTinted(int x, int y, int scaledWidth, int scaledHeight, int tint) {
    int spriteWidth = width;
    int spriteHeight = height;
    int srcX = 0;
    int srcY = 0;
    int innerW = innerWidth;
    int innerH = innerHeight;
    int srcXStep = jvm::idiv((innerW << 16), scaledWidth);
    int srcYStep = jvm::idiv((innerH << 16), scaledHeight);
    int clip = 0;
    if (xOffset > 0) {
        clip = jvm::idiv(((xOffset << 16) + srcXStep - 1), srcXStep);
        x += clip;
        srcX = clip * srcXStep - (xOffset << 16);
    }
    if (yOffset > 0) {
        clip = jvm::idiv(((yOffset << 16) + srcYStep - 1), srcYStep);
        y += clip;
        srcY = clip * srcYStep - (yOffset << 16);
    }
    if (spriteWidth < innerW) {
        scaledWidth = jvm::idiv(((spriteWidth << 16) + srcXStep - srcX - 1), srcXStep);
    }
    if (spriteHeight < innerH) {
        scaledHeight = jvm::idiv(((spriteHeight << 16) + srcYStep - srcY - 1), srcYStep);
    }
    clip = x + y * SoftwareRaster::width;
    int destRowPad = SoftwareRaster::width - scaledWidth;
    if (y + scaledHeight > SoftwareRaster::clipBottom) {
        scaledHeight -= y + scaledHeight - SoftwareRaster::clipBottom;
    }
    int clipped = 0;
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
    blitScaledIndexedTinted(SoftwareRaster::pixels, pixels, pallet, srcX, srcY, clip, destRowPad, scaledWidth, scaledHeight, srcXStep, srcYStep, spriteWidth, tint);
}

void SoftwareIndexedSprite::clear() {
    int i = 0;
    int limit = pixels.length() - 7;
    while (i < limit) {
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
        pixels[i++] = (int8_t)0;
    }
    limit += 7;
    while (i < limit) {
        pixels[i++] = (int8_t)0;
    }
}

void SoftwareIndexedSprite::flipVertical() {
    jvm::JArray<int8_t> rotated = jvm::JArray<int8_t>(width * height);
    int destOff = 0;
    int col = 0;
    for (col = 0; col < width; col++) {
        for (int row = height - 1; row >= 0; row--) {
            rotated[destOff++] = pixels[col + row * width];
        }
    }
    pixels = rotated;
    col = yOffset;
    yOffset = xOffset;
    xOffset = innerHeight - height - col;
    col = height;
    height = width;
    width = col;
    col = innerHeight;
    innerHeight = innerWidth;
    innerWidth = col;
}

void SoftwareIndexedSprite::renderAlpha(int x, int y, int alpha) {
    x += xOffset;
    y += yOffset;
    int destOff = x + y * SoftwareRaster::width;
    int srcOff = 0;
    int height = this->height;
    int width = this->width;
    int destRowPad = SoftwareRaster::width - width;
    int srcRowPad = 0;
    int clip = 0;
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
        blitAlphaBlended(SoftwareRaster::pixels, pixels, pallet, srcOff, destOff, width, height, destRowPad, srcRowPad, alpha);
    }
}

void SoftwareIndexedSprite::trim() {
    if (width == innerWidth && height == innerHeight) {
        return;
    }
    jvm::JArray<int8_t> trimmed = jvm::JArray<int8_t>(innerWidth * innerHeight);
    int srcOff = 0;
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            trimmed[col + xOffset + (row + yOffset) * innerWidth] = pixels[srcOff++];
        }
    }
    pixels = trimmed;
    width = innerWidth;
    height = innerHeight;
    xOffset = 0;
    yOffset = 0;
}

void SoftwareIndexedSprite::renderScaled(int x, int y, int scaledWidth, int scaledHeight) {
    int spriteWidth = width;
    int spriteHeight = height;
    int srcX = 0;
    int srcY = 0;
    int innerW = innerWidth;
    int innerH = innerHeight;
    int srcXStep = jvm::idiv((innerW << 16), scaledWidth);
    int srcYStep = jvm::idiv((innerH << 16), scaledHeight);
    int clip = 0;
    if (xOffset > 0) {
        clip = jvm::idiv(((xOffset << 16) + srcXStep - 1), srcXStep);
        x += clip;
        srcX = clip * srcXStep - (xOffset << 16);
    }
    if (yOffset > 0) {
        clip = jvm::idiv(((yOffset << 16) + srcYStep - 1), srcYStep);
        y += clip;
        srcY = clip * srcYStep - (yOffset << 16);
    }
    if (spriteWidth < innerW) {
        scaledWidth = jvm::idiv(((spriteWidth << 16) + srcXStep - srcX - 1), srcXStep);
    }
    if (spriteHeight < innerH) {
        scaledHeight = jvm::idiv(((spriteHeight << 16) + srcYStep - srcY - 1), srcYStep);
    }
    clip = x + y * SoftwareRaster::width;
    int destRowPad = SoftwareRaster::width - scaledWidth;
    if (y + scaledHeight > SoftwareRaster::clipBottom) {
        scaledHeight -= y + scaledHeight - SoftwareRaster::clipBottom;
    }
    int clipped = 0;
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
    blitScaledIndexed(SoftwareRaster::pixels, pixels, pallet, srcX, srcY, clip, destRowPad, scaledWidth, scaledHeight, srcXStep, srcYStep, spriteWidth);
}

void SoftwareIndexedSprite::renderTransparent(int x, int y) {
    x += xOffset;
    y += yOffset;
    int destOff = x + y * SoftwareRaster::width;
    int srcOff = 0;
    int height = this->height;
    int width = this->width;
    int destRowPad = SoftwareRaster::width - width;
    int srcRowPad = 0;
    int clip = 0;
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
        blitIndexed(SoftwareRaster::pixels, pixels, pallet, srcOff, destOff, width, height, destRowPad, srcRowPad);
    }
}

} // namespace rt4
