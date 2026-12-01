// rt4/SoftwareSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SoftwareSprite.h"

#include <cmath>

#include "rt4/GlobalConfig.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareAlphaSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftwareSprite --------------------------------------------------------

// client!mm.<init> (IIIIII[I)V
SoftwareSprite::SoftwareSprite(jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
}

// client!mm.<init> (II)V
SoftwareSprite::SoftwareSprite(jint width, jint height) {
    this->pixels = jvm::JArray<jint>(width * height);
    this->width = this->innerWidth = width;
    this->height = this->innerHeight = height;
    this->xOffset = this->yOffset = 0;
}

SoftwareSprite::~SoftwareSprite() {
}

// client!mm.a ([I[IIIIIIII)V
void SoftwareSprite::blitOpaque(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint w, jint h, jint dstStep, jint srcStep) {
    jint loopCount = -(w >> 2);
    jint remainder = -(w & 0x3);
    for (jint row = -h; row < 0; row++) {
        jint i = 0;
        jint pixel = 0;
        for (i = loopCount; i < 0; i++) {
            pixel = src[srcOff++];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
            pixel = src[srcOff++];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
            pixel = src[srcOff++];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
            pixel = src[srcOff++];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
        }
        for (i = remainder; i < 0; i++) {
            pixel = src[srcOff++];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!mm.b ([I[IIIIIIII)V
void SoftwareSprite::blitOpaqueReverse(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint w, jint h, jint dstStep, jint srcStep) {
    jint loopCount = -(w >> 2);
    jint remainder = -(w & 0x3);
    for (jint row = -h; row < 0; row++) {
        jint i = 0;
        jint pixel = 0;
        for (i = loopCount; i < 0; i++) {
            pixel = src[srcOff--];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
            pixel = src[srcOff--];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
            pixel = src[srcOff--];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
            pixel = src[srcOff--];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
        }
        for (i = remainder; i < 0; i++) {
            pixel = src[srcOff--];
            if (pixel == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = pixel;
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!mm.a ([I[IIIIIII)V
void SoftwareSprite::blitAllPixels(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint w, jint h, jint dstStep, jint srcStep) {
    for (jint row = -h; row < 0; row++) {
        jint end = dstOff + w - 3;
        while (dstOff < end) {
            [&]() -> jint { jint seq1 = dstOff++; return dst[seq1] = src[srcOff++]; }();
            [&]() -> jint { jint seq2 = dstOff++; return dst[seq2] = src[srcOff++]; }();
            [&]() -> jint { jint seq3 = dstOff++; return dst[seq3] = src[srcOff++]; }();
            [&]() -> jint { jint seq4 = dstOff++; return dst[seq4] = src[srcOff++]; }();
        }
        end += 3;
        while (dstOff < end) {
            [&]() -> jint { jint seq5 = dstOff++; return dst[seq5] = src[srcOff++]; }();
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!mm.a ([I[IIIIIIIIIIII)V
void SoftwareSprite::blitResizedAlpha(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcX, jint srcY, jint dstOff, jint dstStep, jint w, jint h, jint xStep, jint yStep, jint srcWidth, jint alpha) {
    jint invAlpha = 256 - alpha;
    jint startSrcX = srcX;
    for (jint row = -h; row < 0; row++) {
        jint srcRow = (srcY >> 16) * srcWidth;
        for (jint col = -w; col < 0; col++) {
            jint pixel = src[(srcX >> 16) + srcRow];
            if (pixel == 0) {
                dstOff++;
            } else {
                jint dstPixel = dst[dstOff];
                dst[dstOff++] = ((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000)) >> 8;
            }
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

// client!mm.a ([I[IIIIIIIII)V
void SoftwareSprite::drawAlpha(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint startX, jint startY, jint dstStep, jint srcStep, jint alpha) {
    jint invAlpha = 256 - alpha;
    for (jint y = -startY; y < 0; y++) {
        for (jint x = -startX; x < 0; x++) {
            jint color = src[srcOff++];
            if (color == 0) {
                dstOff++;
            } else {
                jint rgb = dst[dstOff];
                dst[dstOff++] = ((((color & 0xFF00FF) * alpha + (rgb & 0xFF00FF) * invAlpha) & -16711936) + (((color & 0xFF00) * alpha + (rgb & 0xFF00) * invAlpha) & 0xFF0000)) >> 8;
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!mm.a ([I[IIIIIIIIIII)V
void SoftwareSprite::drawResized(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcX, jint srcY, jint dstOff, jint dstStep, jint startX, jint startY, jint xStep, jint yStep, jint srcWidth) {
    jint startSrcX = srcX;
    for (jint y = -startY; y < 0; y++) {
        jint srcRow = (srcY >> 16) * srcWidth;
        for (jint x = -startX; x < 0; x++) {
            jint color = src[(srcX >> 16) + srcRow];
            if (color == 0) {
                dstOff++;
            } else {
                dst[dstOff++] = color;
            }
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

// client!gf.a (Lclient!ve;IIB)Lclient!mm;
jvm::Ref<SoftwareSprite> SoftwareSprite::loadSoftwareAlphaSprite(jvm::Ref<Js5> js5, jint id) {
    return SpriteLoader::decode(js5, 0, id) ? SoftwareSprite::createSoftwareAlphaSprite() : jvm::Ref<SoftwareSprite>();
}

// client!hn.d (I)Lclient!mm;
jvm::Ref<SoftwareSprite> SoftwareSprite::createSoftwareAlphaSprite() {
    jint pixelCount = SpriteLoader::innerHeights[0] * SpriteLoader::innerWidths[0];
    jvm::JArray<jbyte> indexedPixels = SpriteLoader::pixels[0];
    jvm::Ref<SoftwareSprite> sprite;
    if (SpriteLoader::hasAlpha[0]) {
        jvm::JArray<jbyte> alphaData = SpriteLoader::alpha[0];
        jvm::JArray<jint> rgbaPixels = jvm::JArray<jint>(pixelCount);
        for (jint i = 0; i < pixelCount; i++) {
            rgbaPixels[i] = ((alphaData[i] & 0xFF) << 24) | SpriteLoader::palette[indexedPixels[i] & 0xFF];
        }
        sprite = jvm::jnew<SoftwareAlphaSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbaPixels);
    } else {
        jvm::JArray<jint> rgbPixels = jvm::JArray<jint>(pixelCount);
        for (jint i = 0; i < pixelCount; i++) {
            rgbPixels[i] = SpriteLoader::palette[indexedPixels[i] & 0xFF];
        }
        sprite = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbPixels);
    }
    SpriteLoader::clear();
    return sprite;
}

// client!mm.d (I)V
void SoftwareSprite::pad(jint padding) {
    if (this->width == this->innerWidth && this->height == this->innerHeight) {
        return;
    }
    jint leftPad = padding;
    if (padding > this->xOffset) {
        leftPad = this->xOffset;
    }
    jint rightPad = padding;
    if (padding + this->xOffset + this->width > this->innerWidth) {
        rightPad = this->innerWidth - this->xOffset - this->width;
    }
    jint topPad = padding;
    if (padding > this->yOffset) {
        topPad = this->yOffset;
    }
    jint bottomPad = padding;
    if (padding + this->yOffset + this->height > this->innerHeight) {
        bottomPad = this->innerHeight - this->yOffset - this->height;
    }
    jint newWidth = this->width + leftPad + rightPad;
    jint newHeight = this->height + topPad + bottomPad;
    jvm::JArray<jint> newPixels = jvm::JArray<jint>(newWidth * newHeight);
    for (jint y = 0; y < this->height; y++) {
        for (jint x = 0; x < this->width; x++) {
            newPixels[(y + topPad) * newWidth + x + leftPad] = this->pixels[y * this->width + x];
        }
    }
    this->pixels = newPixels;
    this->width = newWidth;
    this->height = newHeight;
    this->xOffset -= leftPad;
    this->yOffset -= topPad;
}

// client!mm.a ()V
void SoftwareSprite::flipHorizontal() {
    jvm::JArray<jint> flipped = jvm::JArray<jint>(this->width * this->height);
    jint dstOff = 0;
    for (jint y = 0; y < this->height; y++) {
        for (jint x = this->width - 1; x >= 0; x--) {
            flipped[dstOff++] = this->pixels[x + y * this->width];
        }
    }
    this->pixels = flipped;
    this->xOffset = this->innerWidth - this->width - this->xOffset;
}

// client!mm.c (II)V
void SoftwareSprite::drawPixels(jint x, jint y) {
    x += this->xOffset;
    y += this->yOffset;
    jint dstOff = x + y * SoftwareRaster::width;
    jint srcOff = 0;
    jint h = this->height;
    jint w = this->width;
    jint dstStep = SoftwareRaster::width - w;
    jint srcStep = 0;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        h -= clip;
        y = SoftwareRaster::clipTop;
        srcOff = clip * w;
        dstOff += clip * SoftwareRaster::width;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h -= y + h - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        w -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff += clip;
        dstOff += clip;
        srcStep = clip;
        dstStep += clip;
    }
    if (x + w > SoftwareRaster::clipRight) {
        clip = x + w - SoftwareRaster::clipRight;
        w -= clip;
        srcStep += clip;
        dstStep += clip;
    }
    if (w > 0 && h > 0) {
        SoftwareSprite::blitAllPixels(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

// client!mm.b ()[I
jvm::JArray<jint> SoftwareSprite::toFullImage() {
    jvm::JArray<jint> image = jvm::JArray<jint>(this->innerWidth * this->innerHeight);
    for (jint y = 0; y < this->height; y++) {
        jint srcOff = y * this->width;
        jint dstOff = this->xOffset + (y + this->yOffset) * this->innerWidth;
        for (jint x = 0; x < this->width; x++) {
            jint pixel = this->pixels[srcOff++];
            image[dstOff++] = pixel == 0 ? 0 : pixel | -16777216;
        }
    }
    return image;
}

// client!mm.a (IIIIII)V
void SoftwareSprite::drawRotatedScaled(jint x, jint y, jint pivotX, jint pivotY, jint angle, jint zoom) {
    if (zoom == 0) {
        return;
    }
    jint adjX = x - (this->xOffset << 4);
    jint adjY = y - (this->yOffset << 4);
    jdouble theta = (jdouble)(angle & 0xFFFF) * 9.587379924285257E-5;
    jint sinTheta = jvm::d2i(std::floor(std::sin(theta) * (jdouble)zoom + 0.5));
    jint cosTheta = jvm::d2i(std::floor(std::cos(theta) * (jdouble)zoom + 0.5));
    jint ulX = -adjX * cosTheta + -adjY * sinTheta;
    jint ulY = --adjX * sinTheta + -adjY * cosTheta;
    jint urX = ((this->width << 4) - adjX) * cosTheta + -adjY * sinTheta;
    jint urY = -((this->width << 4) - adjX) * sinTheta + -adjY * cosTheta;
    jint llX = -adjX * cosTheta + ((this->height << 4) - adjY) * sinTheta;
    jint llY = --adjX * sinTheta + ((this->height << 4) - adjY) * cosTheta;
    jint lrX = ((this->width << 4) - adjX) * cosTheta + ((this->height << 4) - adjY) * sinTheta;
    jint lrY = -((this->width << 4) - adjX) * sinTheta + ((this->height << 4) - adjY) * cosTheta;
    jint minX = 0;
    jint maxX = 0;
    if (ulX < urX) {
        minX = ulX;
        maxX = urX;
    } else {
        minX = urX;
        maxX = ulX;
    }
    if (llX < minX) {
        minX = llX;
    }
    if (lrX < minX) {
        minX = lrX;
    }
    if (llX > maxX) {
        maxX = llX;
    }
    if (lrX > maxX) {
        maxX = lrX;
    }
    jint minY = 0;
    jint maxY = 0;
    if (ulY < urY) {
        minY = ulY;
        maxY = urY;
    } else {
        minY = urY;
        maxY = ulY;
    }
    if (llY < minY) {
        minY = llY;
    }
    if (lrY < minY) {
        minY = lrY;
    }
    if (llY > maxY) {
        maxY = llY;
    }
    if (lrY > maxY) {
        maxY = lrY;
    }
    minX >>= 12;
    maxX = (maxX + 4095) >> 12;
    minY >>= 12;
    maxY = (maxY + 4095) >> 12;
    minX += pivotX;
    maxX += pivotX;
    minY += pivotY;
    maxY += pivotY;
    minX >>= 4;
    maxX = (maxX + 15) >> 4;
    minY >>= 4;
    maxY = (maxY + 15) >> 4;
    if (minX < SoftwareRaster::clipLeft) {
        minX = SoftwareRaster::clipLeft;
    }
    if (maxX > SoftwareRaster::clipRight) {
        maxX = SoftwareRaster::clipRight;
    }
    if (minY < SoftwareRaster::clipTop) {
        minY = SoftwareRaster::clipTop;
    }
    if (maxY > SoftwareRaster::clipBottom) {
        maxY = SoftwareRaster::clipBottom;
    }
    maxX = minX - maxX;
    if (maxX >= 0) {
        return;
    }
    maxY = minY - maxY;
    if (maxY >= 0) {
        return;
    }
    jint dstOff = minY * SoftwareRaster::width + minX;
    jdouble invZoom = 1.6777216E7 / (jdouble)zoom;
    jint sinStep = jvm::d2i(std::floor(std::sin(theta) * invZoom + 0.5));
    jint cosStep = jvm::d2i(std::floor(std::cos(theta) * invZoom + 0.5));
    jint pixelOffX = (minX << 4) + 8 - pivotX;
    jint pixelOffY = (minY << 4) + 8 - pivotY;
    jint u = (adjX << 8) - ((pixelOffY * sinStep) >> 4);
    jint v = (adjY << 8) + ((pixelOffY * cosStep) >> 4);
    jint row = 0;
    jint dst = 0;
    jint curV = 0;
    jint col = 0;
    jint pixel = 0;
    jint skip = 0;
    if (cosStep != 0) {
        jint curU = 0;
        if (cosStep < 0) {
            if (sinStep == 0) {
                row = maxY;
                while (row < 0) {
                    dst = dstOff;
                    curU = u + ((pixelOffX * cosStep) >> 4);
                    col = maxX;
                    if (v >= 0 && v - (this->height << 12) < 0) {
                        jint uEdge = 0;
                        if ((uEdge = curU - (this->width << 12)) >= 0) {
                            skip = jvm::idiv((cosStep - uEdge), cosStep);
                            col = maxX + skip;
                            curU += cosStep * skip;
                            dst = dstOff + skip;
                        }
                        jint uLimit = 0;
                        if ((uLimit = jvm::idiv((curU - cosStep), cosStep)) > col) {
                            col = uLimit;
                        }
                        while (col < 0) {
                            pixel = this->pixels[(v >> 12) * this->width + (curU >> 12)];
                            if (pixel == 0) {
                                dst++;
                            } else {
                                SoftwareRaster::pixels[dst++] = pixel;
                            }
                            curU += cosStep;
                            col++;
                        }
                    }
                    row++;
                    v += cosStep;
                    dstOff += SoftwareRaster::width;
                }
            } else if (sinStep < 0) {
                row = maxY;
                while (row < 0) {
                    dst = dstOff;
                    curU = u + ((pixelOffX * cosStep) >> 4);
                    curV = v + ((pixelOffX * sinStep) >> 4);
                    col = maxX;
                    jint uEdge = 0;
                    if ((uEdge = curU - (this->width << 12)) >= 0) {
                        skip = jvm::idiv((cosStep - uEdge), cosStep);
                        col = maxX + skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst = dstOff + skip;
                    }
                    jint uLimit = 0;
                    if ((uLimit = jvm::idiv((curU - cosStep), cosStep)) > col) {
                        col = uLimit;
                    }
                    jint vEdge = 0;
                    if ((vEdge = curV - (this->height << 12)) >= 0) {
                        skip = jvm::idiv((sinStep - vEdge), sinStep);
                        col += skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst += skip;
                    }
                    jint vLimit = 0;
                    if ((vLimit = jvm::idiv((curV - sinStep), sinStep)) > col) {
                        col = vLimit;
                    }
                    while (col < 0) {
                        pixel = this->pixels[(curV >> 12) * this->width + (curU >> 12)];
                        if (pixel == 0) {
                            dst++;
                        } else {
                            SoftwareRaster::pixels[dst++] = pixel;
                        }
                        curU += cosStep;
                        curV += sinStep;
                        col++;
                    }
                    row++;
                    u -= sinStep;
                    v += cosStep;
                    dstOff += SoftwareRaster::width;
                }
            } else {
                row = maxY;
                while (row < 0) {
                    dst = dstOff;
                    curU = u + ((pixelOffX * cosStep) >> 4);
                    curV = v + ((pixelOffX * sinStep) >> 4);
                    col = maxX;
                    jint uEdge = 0;
                    if ((uEdge = curU - (this->width << 12)) >= 0) {
                        skip = jvm::idiv((cosStep - uEdge), cosStep);
                        col = maxX + skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst = dstOff + skip;
                    }
                    jint uLimit = 0;
                    if ((uLimit = jvm::idiv((curU - cosStep), cosStep)) > col) {
                        col = uLimit;
                    }
                    if (curV < 0) {
                        skip = jvm::idiv((sinStep - curV - 1), sinStep);
                        col += skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst += skip;
                    }
                    jint vLimit = 0;
                    if ((vLimit = jvm::idiv((curV + 1 - (this->height << 12) - sinStep), sinStep)) > col) {
                        col = vLimit;
                    }
                    while (col < 0) {
                        pixel = this->pixels[(curV >> 12) * this->width + (curU >> 12)];
                        if (pixel == 0) {
                            dst++;
                        } else {
                            SoftwareRaster::pixels[dst++] = pixel;
                        }
                        curU += cosStep;
                        curV += sinStep;
                        col++;
                    }
                    row++;
                    u -= sinStep;
                    v += cosStep;
                    dstOff += SoftwareRaster::width;
                }
            }
        } else if (sinStep == 0) {
            row = maxY;
            while (row < 0) {
                dst = dstOff;
                curU = u + ((pixelOffX * cosStep) >> 4);
                col = maxX;
                if (v >= 0 && v - (this->height << 12) < 0) {
                    if (curU < 0) {
                        skip = jvm::idiv((cosStep - curU - 1), cosStep);
                        col = maxX + skip;
                        curU += cosStep * skip;
                        dst = dstOff + skip;
                    }
                    jint uLimit = 0;
                    if ((uLimit = jvm::idiv((curU + 1 - (this->width << 12) - cosStep), cosStep)) > col) {
                        col = uLimit;
                    }
                    while (col < 0) {
                        pixel = this->pixels[(v >> 12) * this->width + (curU >> 12)];
                        if (pixel == 0) {
                            dst++;
                        } else {
                            SoftwareRaster::pixels[dst++] = pixel;
                        }
                        curU += cosStep;
                        col++;
                    }
                }
                row++;
                v += cosStep;
                dstOff += SoftwareRaster::width;
            }
        } else if (sinStep < 0) {
            row = maxY;
            while (row < 0) {
                dst = dstOff;
                curU = u + ((pixelOffX * cosStep) >> 4);
                curV = v + ((pixelOffX * sinStep) >> 4);
                col = maxX;
                if (curU < 0) {
                    skip = jvm::idiv((cosStep - curU - 1), cosStep);
                    col = maxX + skip;
                    curU += cosStep * skip;
                    curV += sinStep * skip;
                    dst = dstOff + skip;
                }
                jint uLimit = 0;
                if ((uLimit = jvm::idiv((curU + 1 - (this->width << 12) - cosStep), cosStep)) > col) {
                    col = uLimit;
                }
                jint vEdge = 0;
                if ((vEdge = curV - (this->height << 12)) >= 0) {
                    skip = jvm::idiv((sinStep - vEdge), sinStep);
                    col += skip;
                    curU += cosStep * skip;
                    curV += sinStep * skip;
                    dst += skip;
                }
                jint vLimit = 0;
                if ((vLimit = jvm::idiv((curV - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = this->pixels[(curV >> 12) * this->width + (curU >> 12)];
                    if (pixel == 0) {
                        dst++;
                    } else {
                        SoftwareRaster::pixels[dst++] = pixel;
                    }
                    curU += cosStep;
                    curV += sinStep;
                    col++;
                }
                row++;
                u -= sinStep;
                v += cosStep;
                dstOff += SoftwareRaster::width;
            }
        } else {
            row = maxY;
            while (row < 0) {
                dst = dstOff;
                curU = u + ((pixelOffX * cosStep) >> 4);
                curV = v + ((pixelOffX * sinStep) >> 4);
                col = maxX;
                if (curU < 0) {
                    skip = jvm::idiv((cosStep - curU - 1), cosStep);
                    col = maxX + skip;
                    curU += cosStep * skip;
                    curV += sinStep * skip;
                    dst = dstOff + skip;
                }
                jint uLimit = 0;
                if ((uLimit = jvm::idiv((curU + 1 - (this->width << 12) - cosStep), cosStep)) > col) {
                    col = uLimit;
                }
                if (curV < 0) {
                    skip = jvm::idiv((sinStep - curV - 1), sinStep);
                    col += skip;
                    curU += cosStep * skip;
                    curV += sinStep * skip;
                    dst += skip;
                }
                jint vLimit = 0;
                if ((vLimit = jvm::idiv((curV + 1 - (this->height << 12) - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = this->pixels[(curV >> 12) * this->width + (curU >> 12)];
                    if (pixel == 0) {
                        dst++;
                    } else {
                        SoftwareRaster::pixels[dst++] = pixel;
                    }
                    curU += cosStep;
                    curV += sinStep;
                    col++;
                }
                row++;
                u -= sinStep;
                v += cosStep;
                dstOff += SoftwareRaster::width;
            }
        }
    } else if (sinStep == 0) {
        row = maxY;
        while (row < 0) {
            dst = dstOff;
            col = maxX;
            if (u >= 0 && v >= 0 && u - (this->width << 12) < 0 && v - (this->height << 12) < 0) {
                while (col < 0) {
                    pixel = this->pixels[(v >> 12) * this->width + (u >> 12)];
                    if (pixel == 0) {
                        dst++;
                    } else {
                        SoftwareRaster::pixels[dst++] = pixel;
                    }
                    col++;
                }
            }
            row++;
            dstOff += SoftwareRaster::width;
        }
    } else if (sinStep < 0) {
        row = maxY;
        while (row < 0) {
            dst = dstOff;
            curV = v + ((pixelOffX * sinStep) >> 4);
            col = maxX;
            if (u >= 0 && u - (this->width << 12) < 0) {
                jint vEdge = 0;
                if ((vEdge = curV - (this->height << 12)) >= 0) {
                    skip = jvm::idiv((sinStep - vEdge), sinStep);
                    col = maxX + skip;
                    curV += sinStep * skip;
                    dst = dstOff + skip;
                }
                jint vLimit = 0;
                if ((vLimit = jvm::idiv((curV - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = this->pixels[(curV >> 12) * this->width + (u >> 12)];
                    if (pixel == 0) {
                        dst++;
                    } else {
                        SoftwareRaster::pixels[dst++] = pixel;
                    }
                    curV += sinStep;
                    col++;
                }
            }
            row++;
            u -= sinStep;
            dstOff += SoftwareRaster::width;
        }
    } else {
        row = maxY;
        while (row < 0) {
            dst = dstOff;
            curV = v + ((pixelOffX * sinStep) >> 4);
            col = maxX;
            if (u >= 0 && u - (this->width << 12) < 0) {
                if (curV < 0) {
                    skip = jvm::idiv((sinStep - curV - 1), sinStep);
                    col = maxX + skip;
                    curV += sinStep * skip;
                    dst = dstOff + skip;
                }
                jint vLimit = 0;
                if ((vLimit = jvm::idiv((curV + 1 - (this->height << 12) - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = this->pixels[(curV >> 12) * this->width + (u >> 12)];
                    if (pixel == 0) {
                        dst++;
                    } else {
                        SoftwareRaster::pixels[dst++] = pixel;
                    }
                    curV += sinStep;
                    col++;
                }
            }
            row++;
            u -= sinStep;
            dstOff += SoftwareRaster::width;
        }
    }
}

// client!mm.e (I)V
void SoftwareSprite::drawOutline(jint rgb) {
    jvm::JArray<jint> dest = jvm::JArray<jint>(this->width * this->height);
    jint destOff = 0;
    for (jint y = 0; y < this->height; y++) {
        for (jint x = 0; x < this->width; x++) {
            jint src = this->pixels[destOff];
            if (src == 0) {
                if (x > 0 && this->pixels[destOff - 1] != 0) {
                    src = rgb;
                } else if (y > 0 && this->pixels[destOff - this->width] != 0) {
                    src = rgb;
                } else if (x < this->width - 1 && this->pixels[destOff + 1] != 0) {
                    src = rgb;
                } else if (y < this->height - 1 && this->pixels[destOff + this->width] != 0) {
                    src = rgb;
                }
            }
            dest[destOff++] = src;
        }
    }
    this->pixels = dest;
}

// client!mm.c ()V
void SoftwareSprite::makeTarget() {
    SoftwareRaster::setSize(this->pixels, this->width, this->height);
}

// client!mm.a (IIIIIIDI)V
void SoftwareSprite::drawRotatedFixed(jint x, jint y, jdouble theta) {
    try {
        jint sinTheta = jvm::d2i((std::sin(theta) * 65536.0));
        jint cosTheta = jvm::d2i((std::cos(theta) * 65536.0));
        jint sinStep = (sinTheta * 256) >> 8;
        jint cosStep = (cosTheta * 256) >> 8;
        jint u = sinStep * -10 + cosStep * -10 + 983040;
        jint v = cosStep * -10 + 983040 - sinStep * -10;
        jint dstOff = x + y * SoftwareRaster::width;
        for (jint row = 0; row < 20; row++) {
            jint dst = dstOff;
            jint curU = u;
            jint curV = v;
            for (jint col = -20; col < 0; col++) {
                jint pixel = this->pixels[(curU >> 16) + (curV >> 16) * this->width];
                if (pixel == 0) {
                    dst++;
                } else {
                    SoftwareRaster::pixels[dst++] = pixel;
                }
                curU += cosStep;
                curV -= sinStep;
            }
            u += sinStep;
            v += cosStep;
            dstOff += SoftwareRaster::width;
        }
    } catch (const jvm::Exception&) {
    }
}

// client!mm.d (II)V
void SoftwareSprite::renderHorizontalFlip(jint x, jint y) {
    x += this->innerWidth - this->width - this->xOffset;
    y += this->yOffset;
    jint dstOff = x + y * SoftwareRaster::width;
    jint srcOff = this->width - 1;
    jint h = this->height;
    jint w = this->width;
    jint dstStep = SoftwareRaster::width - w;
    jint srcStep = w + w;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        h -= clip;
        y = SoftwareRaster::clipTop;
        srcOff += clip * w;
        dstOff += clip * SoftwareRaster::width;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h -= y + h - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        w -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff -= clip;
        dstOff += clip;
        srcStep -= clip;
        dstStep += clip;
    }
    if (x + w > SoftwareRaster::clipRight) {
        clip = x + w - SoftwareRaster::clipRight;
        w -= clip;
        srcStep -= clip;
        dstStep += clip;
    }
    if (w > 0 && h > 0) {
        SoftwareSprite::blitOpaqueReverse(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

// client!mm.a (III)V
void SoftwareSprite::renderAlpha(jint x, jint y, jint alpha) {
    x += this->xOffset;
    y += this->yOffset;
    jint dstOff = x + y * SoftwareRaster::width;
    jint srcOff = 0;
    jint h = this->height;
    jint w = this->width;
    jint dstStep = SoftwareRaster::width - w;
    jint srcStep = 0;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        h -= clip;
        y = SoftwareRaster::clipTop;
        srcOff = clip * w;
        dstOff += clip * SoftwareRaster::width;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h -= y + h - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        w -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff += clip;
        dstOff += clip;
        srcStep = clip;
        dstStep += clip;
    }
    if (x + w > SoftwareRaster::clipRight) {
        clip = x + w - SoftwareRaster::clipRight;
        w -= clip;
        srcStep += clip;
        dstStep += clip;
    }
    if (w > 0 && h > 0) {
        SoftwareSprite::drawAlpha(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep, alpha);
    }
}

// client!mm.e (II)V
void SoftwareSprite::render(jint x, jint y) {
    x += this->xOffset;
    y += this->yOffset;
    jint dstOff = x + y * SoftwareRaster::width;
    jint srcOff = 0;
    jint h = this->height;
    jint w = this->width;
    jint dstStep = SoftwareRaster::width - w;
    jint srcStep = 0;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        h -= clip;
        y = SoftwareRaster::clipTop;
        srcOff = clip * w;
        dstOff += clip * SoftwareRaster::width;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h -= y + h - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        w -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff += clip;
        dstOff += clip;
        srcStep = clip;
        dstStep += clip;
    }
    if (x + w > SoftwareRaster::clipRight) {
        clip = x + w - SoftwareRaster::clipRight;
        w -= clip;
        srcStep += clip;
        dstStep += clip;
    }
    if (w > 0 && h > 0) {
        SoftwareSprite::blitOpaque(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

// client!mm.d ()V
void SoftwareSprite::flipVertical() {
    jvm::JArray<jint> flipped = jvm::JArray<jint>(this->width * this->height);
    jint dstOff = 0;
    for (jint y = this->height - 1; y >= 0; y--) {
        for (jint x = 0; x < this->width; x++) {
            flipped[dstOff++] = this->pixels[x + y * this->width];
        }
    }
    this->pixels = flipped;
    this->yOffset = this->innerHeight - this->height - this->yOffset;
}

// client!mm.a (IIIIIIII[I[I)V
void SoftwareSprite::renderRotated(jint x, jint y, jint w, jint h, jint anchorX, jint anchorY, jint theta, jint zoom, jvm::JArray<jint> lineStarts, jvm::JArray<jint> lineWidths) {
    try {
        jint centerX = -w / 2;
        jint centerY = -h / 2;
        jint sin1 = jvm::d2i((std::sin((jdouble)theta / 326.11) * 65536.0));
        jint cos1 = jvm::d2i((std::cos((jdouble)theta / 326.11) * 65536.0));
        jint sin = (sin1 * zoom) >> 8;
        jint cos = (cos1 * zoom) >> 8;
        jint originX = (anchorX << 16) + centerY * sin + centerX * cos;
        jint originY = (anchorY << 16) + (centerY * cos - centerX * sin);
        jint origin = x + y * SoftwareRaster::width;
        for (jint iy = 0; iy < h; iy++) {
            jint start = lineStarts[iy];
            jint dstOff = origin + start;
            jint dstX = originX + cos * start;
            jint dstY = originY - sin * start;
            for (jint ix = -lineWidths[iy]; ix < 0; ix++) {
                if (GlobalConfig::BILINEAR_MINIMAP) {
                    jint x1 = dstX >> 16;
                    jint y1 = dstY >> 16;
                    jint x2 = x1 + 1;
                    jint y2 = y1 + 1;
                    jint sampleColor1 = this->pixels[x1 + y1 * this->width];
                    jint sampleColor2 = this->pixels[x2 + y1 * this->width];
                    jint sampleColor3 = this->pixels[x1 + y2 * this->width];
                    jint sampleColor4 = this->pixels[x2 + y2 * this->width];
                    jint x1Distance = (dstX >> 8) - (x1 << 8);
                    jint y1Distance = (dstY >> 8) - (y1 << 8);
                    jint x2Distance = (x2 << 8) - (dstX >> 8);
                    jint y2Distance = (y2 << 8) - (dstY >> 8);
                    jint sampleAlpha1 = x2Distance * y2Distance;
                    jint sampleAlpha2 = x1Distance * y2Distance;
                    jint sampleAlpha3 = x2Distance * y1Distance;
                    jint sampleAlpha4 = x1Distance * y1Distance;
                    jint red = (((sampleColor1 >> 16) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 16) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 16) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 16) & 0xff) * sampleAlpha4) & 0xff0000;
                    jint green = ((((sampleColor1 >> 8) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 8) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 8) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 8) & 0xff) * sampleAlpha4) >> 8) & 0xff00;
                    jint blue = ((sampleColor1 & 0xff) * sampleAlpha1 + (sampleColor2 & 0xff) * sampleAlpha2 + (sampleColor3 & 0xff) * sampleAlpha3 + (sampleColor4 & 0xff) * sampleAlpha4) >> 16;
                    SoftwareRaster::pixels[dstOff++] = red | green | blue;
                } else {
                    SoftwareRaster::pixels[dstOff++] = this->pixels[(dstX >> 16) + (dstY >> 16) * this->width];
                }
                dstX += cos;
                dstY -= sin;
            }
            originX += sin;
            originY += cos;
            origin += SoftwareRaster::width;
        }
    } catch (const jvm::Exception&) {
    }
}

// client!mm.e ()V
void SoftwareSprite::trim() {
    if (this->width == this->innerWidth && this->height == this->innerHeight) {
        return;
    }
    jvm::JArray<jint> trimmed = jvm::JArray<jint>(this->innerWidth * this->innerHeight);
    for (jint y = 0; y < this->height; y++) {
        for (jint x = 0; x < this->width; x++) {
            trimmed[(y + this->yOffset) * this->innerWidth + x + this->xOffset] = this->pixels[y * this->width + x];
        }
    }
    this->pixels = trimmed;
    this->width = this->innerWidth;
    this->height = this->innerHeight;
    this->xOffset = 0;
    this->yOffset = 0;
}

// client!mm.a (II[I[I)V
void SoftwareSprite::drawClipped(jint x, jint y, jvm::JArray<jint> clipStarts, jvm::JArray<jint> clipWidths) {
    if (SoftwareRaster::clipBottom - SoftwareRaster::clipTop != clipStarts.length()) {
        throw jvm::IllegalStateException();
    }
    x += this->xOffset;
    y += this->yOffset;
    jint srcOff = 0;
    jint h = this->height;
    jint w = this->width;
    jint dstStep = SoftwareRaster::width - w;
    jint srcStep = 0;
    jint dstOff = x + y * SoftwareRaster::width;
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        h -= clip;
        y = SoftwareRaster::clipTop;
        srcOff = clip * w;
        dstOff += clip * SoftwareRaster::width;
    }
    if (y + h > SoftwareRaster::clipBottom) {
        h -= y + h - SoftwareRaster::clipBottom;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        w -= clip;
        x = SoftwareRaster::clipLeft;
        srcOff += clip;
        dstOff += clip;
        srcStep = clip;
        dstStep += clip;
    }
    if (x + w > SoftwareRaster::clipRight) {
        clip = x + w - SoftwareRaster::clipRight;
        w -= clip;
        srcStep += clip;
        dstStep += clip;
    }
    if ((w <= 0) || (h <= 0)) {
        return;
    }
    clip = x - SoftwareRaster::clipLeft;
    jint startRow = y - SoftwareRaster::clipTop;
    for (jint row = startRow; row < startRow + h; row++) {
        jint start = clipStarts[row];
        jint visibleWidth = clipWidths[row];
        jint remaining = w;
        jint offset = 0;
        if (clip > start) {
            offset = clip - start;
            if (offset >= visibleWidth) {
                srcOff += w + srcStep;
                dstOff += w + dstStep;
                continue;
            }
            visibleWidth -= offset;
        } else {
            offset = start - clip;
            if (offset >= w) {
                srcOff += w + srcStep;
                dstOff += w + dstStep;
                continue;
            }
            srcOff += offset;
            remaining = w - offset;
            dstOff += offset;
        }
        offset = 0;
        if (remaining < visibleWidth) {
            visibleWidth = remaining;
        } else {
            offset = remaining - visibleWidth;
        }
        for (jint i = -visibleWidth; i < 0; i++) {
            jint pixel = this->pixels[srcOff++];
            if (pixel == 0) {
                dstOff++;
            } else {
                SoftwareRaster::pixels[dstOff++] = pixel;
            }
        }
        srcOff += offset + srcStep;
        dstOff += offset + dstStep;
    }
}

// client!mm.b (IIIIIIII[I[I)V
void SoftwareSprite::renderRotated(jint x, jint y, jint w, jint h, jint anchorX, jint anchorY, jint theta, jvm::JArray<jint> lineStart, jvm::JArray<jint> lineWidth) {
    try {
        jint centerX = -w / 2;
        jint centerY = -h / 2;
        jint sin1 = jvm::d2i((std::sin((jdouble)theta / 326.11) * 65536.0));
        jint cos1 = jvm::d2i((std::cos((jdouble)theta / 326.11) * 65536.0));
        jint sin = (sin1 * 256) >> 8;
        jint cos = (cos1 * 256) >> 8;
        jint originX = (anchorX << 16) + centerY * sin + centerX * cos;
        jint originY = (anchorY << 16) + (centerY * cos - centerX * sin);
        jint origin = x + y * SoftwareRaster::width;
        for (jint iy = 0; iy < h; iy++) {
            jint start = lineStart[iy];
            jint dstOff = origin + start;
            jint dstX = originX + cos * start;
            jint dstY = originY - sin * start;
            for (jint ix = -lineWidth[iy]; ix < 0; ix++) {
                jint color = this->pixels[(dstX >> 16) + (dstY >> 16) * this->width];
                if (color == 0) {
                    dstOff++;
                } else {
                    if (GlobalConfig::BILINEAR_MINIMAP) {
                        jint x1 = dstX >> 16;
                        jint y1 = dstY >> 16;
                        jint x2 = x1 + 1;
                        jint y2 = y1 + 1;
                        jint sampleColor1 = this->pixels[x1 + y1 * this->width];
                        jint sampleColor2 = this->pixels[x2 + y1 * this->width];
                        jint sampleColor3 = this->pixels[x1 + y2 * this->width];
                        jint sampleColor4 = this->pixels[x2 + y2 * this->width];
                        jint x1Distance = (dstX >> 8) - (x1 << 8);
                        jint y1Distance = (dstY >> 8) - (y1 << 8);
                        jint x2Distance = (x2 << 8) - (dstX >> 8);
                        jint y2Distance = (y2 << 8) - (dstY >> 8);
                        jint sampleAlpha1 = x2Distance * y2Distance;
                        jint sampleAlpha2 = x1Distance * y2Distance;
                        jint sampleAlpha3 = x2Distance * y1Distance;
                        jint sampleAlpha4 = x1Distance * y1Distance;
                        jint red = (((sampleColor1 >> 16) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 16) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 16) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 16) & 0xff) * sampleAlpha4) & 0xff0000;
                        jint green = ((((sampleColor1 >> 8) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 8) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 8) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 8) & 0xff) * sampleAlpha4) >> 8) & 0xff00;
                        jint blue = ((sampleColor1 & 0xff) * sampleAlpha1 + (sampleColor2 & 0xff) * sampleAlpha2 + (sampleColor3 & 0xff) * sampleAlpha3 + (sampleColor4 & 0xff) * sampleAlpha4) >> 16;
                        SoftwareRaster::pixels[dstOff++] = red | green | blue;
                    } else {
                        SoftwareRaster::pixels[dstOff++] = color;
                    }
                }
                dstX += cos;
                dstY -= sin;
            }
            originX += sin;
            originY += cos;
            origin += SoftwareRaster::width;
        }
    } catch (const jvm::Exception&) {
    }
}

// client!mm.f (I)V
void SoftwareSprite::drawShadow(jint rgb) {
    for (jint y = this->height - 1; y > 0; y--) {
        jint row = y * this->width;
        for (jint x = this->width - 1; x > 0; x--) {
            if (this->pixels[x + row] == 0 && this->pixels[x + row - this->width - 1] != 0) {
                this->pixels[x + row] = rgb;
            }
        }
    }
}

// client!mm.b (IIIII)V
void SoftwareSprite::renderAlpha(jint x, jint y, jint scaledW, jint scaledH, jint alpha) {
    if ((scaledW <= 0) || (scaledH <= 0)) {
        return;
    }
    jint srcW = this->width;
    jint srcH = this->height;
    jint srcX = 0;
    jint srcY = 0;
    jint fullW = this->innerWidth;
    jint fullH = this->innerHeight;
    jint xStep = jvm::idiv((fullW << 16), scaledW);
    jint yStep = jvm::idiv((fullH << 16), scaledH);
    jint dstOff = 0;
    if (this->xOffset > 0) {
        dstOff = jvm::idiv(((this->xOffset << 16) + xStep - 1), xStep);
        x += dstOff;
        srcX = dstOff * xStep - (this->xOffset << 16);
    }
    if (this->yOffset > 0) {
        dstOff = jvm::idiv(((this->yOffset << 16) + yStep - 1), yStep);
        y += dstOff;
        srcY = dstOff * yStep - (this->yOffset << 16);
    }
    if (srcW < fullW) {
        scaledW = jvm::idiv(((srcW << 16) + xStep - srcX - 1), xStep);
    }
    if (srcH < fullH) {
        scaledH = jvm::idiv(((srcH << 16) + yStep - srcY - 1), yStep);
    }
    dstOff = x + y * SoftwareRaster::width;
    jint dstStep = SoftwareRaster::width - scaledW;
    if (y + scaledH > SoftwareRaster::clipBottom) {
        scaledH -= y + scaledH - SoftwareRaster::clipBottom;
    }
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        scaledH -= clip;
        dstOff += clip * SoftwareRaster::width;
        srcY += yStep * clip;
    }
    if (x + scaledW > SoftwareRaster::clipRight) {
        clip = x + scaledW - SoftwareRaster::clipRight;
        scaledW -= clip;
        dstStep += clip;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        scaledW -= clip;
        dstOff += clip;
        srcX += xStep * clip;
        dstStep += clip;
    }
    SoftwareSprite::blitResizedAlpha(SoftwareRaster::pixels, this->pixels, srcX, srcY, dstOff, dstStep, scaledW, scaledH, xStep, yStep, srcW, alpha);
}

// client!mm.b (III)V
void SoftwareSprite::adjustRgb(jint rAdj, jint gAdj, jint bAdj) {
    for (jint i = 0; i < this->pixels.length(); i++) {
        jint pixel = this->pixels[i];
        if (pixel != 0) {
            jint r = (pixel >> 16) & 0xFF;
            r += rAdj;
            if (r < 1) {
                r = 1;
            } else if (r > 255) {
                r = 255;
            }
            jint g = (pixel >> 8) & 0xFF;
            g += gAdj;
            if (g < 1) {
                g = 1;
            } else if (g > 255) {
                g = 255;
            }
            jint b = pixel & 0xFF;
            b += bAdj;
            if (b < 1) {
                b = 1;
            } else if (b > 255) {
                b = 255;
            }
            this->pixels[i] = (r << 16) + (g << 8) + b;
        }
    }
}

// client!mm.a (IIII)V
void SoftwareSprite::renderResized(jint x, jint y, jint width, jint height) {
    if ((width <= 0) || (height <= 0)) {
        return;
    }
    jint srcW = this->width;
    jint srcH = this->height;
    jint srcX = 0;
    jint srcY = 0;
    jint fullW = this->innerWidth;
    jint fullH = this->innerHeight;
    jint xStep = jvm::idiv((fullW << 16), width);
    jint yStep = jvm::idiv((fullH << 16), height);
    jint dstOff = 0;
    if (this->xOffset > 0) {
        dstOff = jvm::idiv(((this->xOffset << 16) + xStep - 1), xStep);
        x += dstOff;
        srcX = dstOff * xStep - (this->xOffset << 16);
    }
    if (this->yOffset > 0) {
        dstOff = jvm::idiv(((this->yOffset << 16) + yStep - 1), yStep);
        y += dstOff;
        srcY = dstOff * yStep - (this->yOffset << 16);
    }
    if (srcW < fullW) {
        width = jvm::idiv(((srcW << 16) + xStep - srcX - 1), xStep);
    }
    if (srcH < fullH) {
        height = jvm::idiv(((srcH << 16) + yStep - srcY - 1), yStep);
    }
    dstOff = x + y * SoftwareRaster::width;
    jint dstStep = SoftwareRaster::width - width;
    if (y + height > SoftwareRaster::clipBottom) {
        height -= y + height - SoftwareRaster::clipBottom;
    }
    jint clip = 0;
    if (y < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - y;
        height -= clip;
        dstOff += clip * SoftwareRaster::width;
        srcY += yStep * clip;
    }
    if (x + width > SoftwareRaster::clipRight) {
        clip = x + width - SoftwareRaster::clipRight;
        width -= clip;
        dstStep += clip;
    }
    if (x < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - x;
        width -= clip;
        dstOff += clip;
        srcX += xStep * clip;
        dstStep += clip;
    }
    SoftwareSprite::drawResized(SoftwareRaster::pixels, this->pixels, srcX, srcY, dstOff, dstStep, width, height, xStep, yStep, srcW);
}


} // namespace rt4
