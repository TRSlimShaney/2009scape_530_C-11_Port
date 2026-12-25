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

SoftwareSprite::SoftwareSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int> pixels) {
    this->innerWidth = innerWidth;
    this->innerHeight = innerHeight;
    this->xOffset = xOffset;
    this->yOffset = yOffset;
    this->width = width;
    this->height = height;
    this->pixels = pixels;
}

SoftwareSprite::SoftwareSprite(int width, int height) {
    pixels = jvm::JArray<int>(width * height);
    this->width = innerWidth = width;
    this->height = innerHeight = height;
    xOffset = yOffset = 0;
}

SoftwareSprite::~SoftwareSprite() {
}

void SoftwareSprite::blitOpaque(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep) {
    int loopCount = -(w >> 2);
    int remainder = -(w & 0x3);
    for (int row = -h; row < 0; row++) {
        int i = 0;
        int pixel = 0;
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

void SoftwareSprite::blitOpaqueReverse(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep) {
    int loopCount = -(w >> 2);
    int remainder = -(w & 0x3);
    for (int row = -h; row < 0; row++) {
        int i = 0;
        int pixel = 0;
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

void SoftwareSprite::blitAllPixels(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep) {
    for (int row = -h; row < 0; row++) {
        int end = dstOff + w - 3;
        while (dstOff < end) {
            [&]() -> int { int seq1 = dstOff++; return dst[seq1] = src[srcOff++]; }();
            [&]() -> int { int seq2 = dstOff++; return dst[seq2] = src[srcOff++]; }();
            [&]() -> int { int seq3 = dstOff++; return dst[seq3] = src[srcOff++]; }();
            [&]() -> int { int seq4 = dstOff++; return dst[seq4] = src[srcOff++]; }();
        }
        end += 3;
        while (dstOff < end) {
            [&]() -> int { int seq5 = dstOff++; return dst[seq5] = src[srcOff++]; }();
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

void SoftwareSprite::blitResizedAlpha(jvm::JArray<int> dst, jvm::JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int w, int h, int xStep, int yStep, int srcWidth, int alpha) {
    int invAlpha = 256 - alpha;
    int startSrcX = srcX;
    for (int row = -h; row < 0; row++) {
        int srcRow = (srcY >> 16) * srcWidth;
        for (int col = -w; col < 0; col++) {
            int pixel = src[(srcX >> 16) + srcRow];
            if (pixel == 0) {
                dstOff++;
            } else {
                int dstPixel = dst[dstOff];
                dst[dstOff++] = ((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000)) >> 8;
            }
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

void SoftwareSprite::drawAlpha(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int startX, int startY, int dstStep, int srcStep, int alpha) {
    int invAlpha = 256 - alpha;
    for (int y = -startY; y < 0; y++) {
        for (int x = -startX; x < 0; x++) {
            int color = src[srcOff++];
            if (color == 0) {
                dstOff++;
            } else {
                int rgb = dst[dstOff];
                dst[dstOff++] = ((((color & 0xFF00FF) * alpha + (rgb & 0xFF00FF) * invAlpha) & -16711936) + (((color & 0xFF00) * alpha + (rgb & 0xFF00) * invAlpha) & 0xFF0000)) >> 8;
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

void SoftwareSprite::drawResized(jvm::JArray<int> dst, jvm::JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int startX, int startY, int xStep, int yStep, int srcWidth) {
    int startSrcX = srcX;
    for (int y = -startY; y < 0; y++) {
        int srcRow = (srcY >> 16) * srcWidth;
        for (int x = -startX; x < 0; x++) {
            int color = src[(srcX >> 16) + srcRow];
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

jvm::Ref<SoftwareSprite> SoftwareSprite::loadSoftwareAlphaSprite(jvm::Ref<Js5> js5, int id) {
    return SpriteLoader::decode(js5, 0, id) ? createSoftwareAlphaSprite() : jvm::Ref<SoftwareSprite>();
}

jvm::Ref<SoftwareSprite> SoftwareSprite::createSoftwareAlphaSprite() {
    int pixelCount = SpriteLoader::innerHeights[0] * SpriteLoader::innerWidths[0];
    jvm::JArray<int8_t> indexedPixels = SpriteLoader::pixels[0];
    jvm::Ref<SoftwareSprite> sprite;
    if (SpriteLoader::hasAlpha[0]) {
        jvm::JArray<int8_t> alphaData = SpriteLoader::alpha[0];
        jvm::JArray<int> rgbaPixels = jvm::JArray<int>(pixelCount);
        for (int i = 0; i < pixelCount; i++) {
            rgbaPixels[i] = ((alphaData[i] & 0xFF) << 24) | SpriteLoader::palette[indexedPixels[i] & 0xFF];
        }
        sprite = jvm::jnew<SoftwareAlphaSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbaPixels);
    } else {
        jvm::JArray<int> rgbPixels = jvm::JArray<int>(pixelCount);
        for (int i = 0; i < pixelCount; i++) {
            rgbPixels[i] = SpriteLoader::palette[indexedPixels[i] & 0xFF];
        }
        sprite = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbPixels);
    }
    SpriteLoader::clear();
    return sprite;
}

void SoftwareSprite::pad(int padding) {
    if (width == innerWidth && height == innerHeight) {
        return;
    }
    int leftPad = padding;
    if (padding > xOffset) {
        leftPad = xOffset;
    }
    int rightPad = padding;
    if (padding + xOffset + width > innerWidth) {
        rightPad = innerWidth - xOffset - width;
    }
    int topPad = padding;
    if (padding > yOffset) {
        topPad = yOffset;
    }
    int bottomPad = padding;
    if (padding + yOffset + height > innerHeight) {
        bottomPad = innerHeight - yOffset - height;
    }
    int newWidth = width + leftPad + rightPad;
    int newHeight = height + topPad + bottomPad;
    jvm::JArray<int> newPixels = jvm::JArray<int>(newWidth * newHeight);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            newPixels[(y + topPad) * newWidth + x + leftPad] = pixels[y * width + x];
        }
    }
    pixels = newPixels;
    width = newWidth;
    height = newHeight;
    xOffset -= leftPad;
    yOffset -= topPad;
}

void SoftwareSprite::flipHorizontal() {
    jvm::JArray<int> flipped = jvm::JArray<int>(width * height);
    int dstOff = 0;
    for (int y = 0; y < height; y++) {
        for (int x = width - 1; x >= 0; x--) {
            flipped[dstOff++] = pixels[x + y * width];
        }
    }
    pixels = flipped;
    xOffset = innerWidth - width - xOffset;
}

void SoftwareSprite::drawPixels(int x, int y) {
    x += xOffset;
    y += yOffset;
    int dstOff = x + y * SoftwareRaster::width;
    int srcOff = 0;
    int h = height;
    int w = width;
    int dstStep = SoftwareRaster::width - w;
    int srcStep = 0;
    int clip = 0;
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
        blitAllPixels(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

jvm::JArray<int> SoftwareSprite::toFullImage() {
    jvm::JArray<int> image = jvm::JArray<int>(innerWidth * innerHeight);
    for (int y = 0; y < height; y++) {
        int srcOff = y * width;
        int dstOff = xOffset + (y + yOffset) * innerWidth;
        for (int x = 0; x < width; x++) {
            int pixel = pixels[srcOff++];
            image[dstOff++] = pixel == 0 ? 0 : pixel | -16777216;
        }
    }
    return image;
}

void SoftwareSprite::drawRotatedScaled(int x, int y, int pivotX, int pivotY, int angle, int zoom) {
    if (zoom == 0) {
        return;
    }
    int adjX = x - (xOffset << 4);
    int adjY = y - (yOffset << 4);
    double theta = (double)(angle & 0xFFFF) * 9.587379924285257E-5;
    int sinTheta = jvm::d2i(std::floor(std::sin(theta) * (double)zoom + 0.5));
    int cosTheta = jvm::d2i(std::floor(std::cos(theta) * (double)zoom + 0.5));
    int ulX = -adjX * cosTheta + -adjY * sinTheta;
    int ulY = --adjX * sinTheta + -adjY * cosTheta;
    int urX = ((width << 4) - adjX) * cosTheta + -adjY * sinTheta;
    int urY = -((width << 4) - adjX) * sinTheta + -adjY * cosTheta;
    int llX = -adjX * cosTheta + ((height << 4) - adjY) * sinTheta;
    int llY = --adjX * sinTheta + ((height << 4) - adjY) * cosTheta;
    int lrX = ((width << 4) - adjX) * cosTheta + ((height << 4) - adjY) * sinTheta;
    int lrY = -((width << 4) - adjX) * sinTheta + ((height << 4) - adjY) * cosTheta;
    int minX = 0;
    int maxX = 0;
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
    int minY = 0;
    int maxY = 0;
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
    int dstOff = minY * SoftwareRaster::width + minX;
    double invZoom = 1.6777216E7 / (double)zoom;
    int sinStep = jvm::d2i(std::floor(std::sin(theta) * invZoom + 0.5));
    int cosStep = jvm::d2i(std::floor(std::cos(theta) * invZoom + 0.5));
    int pixelOffX = (minX << 4) + 8 - pivotX;
    int pixelOffY = (minY << 4) + 8 - pivotY;
    int u = (adjX << 8) - ((pixelOffY * sinStep) >> 4);
    int v = (adjY << 8) + ((pixelOffY * cosStep) >> 4);
    int row = 0;
    int dst = 0;
    int curV = 0;
    int col = 0;
    int pixel = 0;
    int skip = 0;
    if (cosStep != 0) {
        int curU = 0;
        if (cosStep < 0) {
            if (sinStep == 0) {
                row = maxY;
                while (row < 0) {
                    dst = dstOff;
                    curU = u + ((pixelOffX * cosStep) >> 4);
                    col = maxX;
                    if (v >= 0 && v - (height << 12) < 0) {
                        int uEdge = 0;
                        if ((uEdge = curU - (width << 12)) >= 0) {
                            skip = jvm::idiv((cosStep - uEdge), cosStep);
                            col = maxX + skip;
                            curU += cosStep * skip;
                            dst = dstOff + skip;
                        }
                        int uLimit = 0;
                        if ((uLimit = jvm::idiv((curU - cosStep), cosStep)) > col) {
                            col = uLimit;
                        }
                        while (col < 0) {
                            pixel = pixels[(v >> 12) * width + (curU >> 12)];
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
                    int uEdge = 0;
                    if ((uEdge = curU - (width << 12)) >= 0) {
                        skip = jvm::idiv((cosStep - uEdge), cosStep);
                        col = maxX + skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst = dstOff + skip;
                    }
                    int uLimit = 0;
                    if ((uLimit = jvm::idiv((curU - cosStep), cosStep)) > col) {
                        col = uLimit;
                    }
                    int vEdge = 0;
                    if ((vEdge = curV - (height << 12)) >= 0) {
                        skip = jvm::idiv((sinStep - vEdge), sinStep);
                        col += skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst += skip;
                    }
                    int vLimit = 0;
                    if ((vLimit = jvm::idiv((curV - sinStep), sinStep)) > col) {
                        col = vLimit;
                    }
                    while (col < 0) {
                        pixel = pixels[(curV >> 12) * width + (curU >> 12)];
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
                    int uEdge = 0;
                    if ((uEdge = curU - (width << 12)) >= 0) {
                        skip = jvm::idiv((cosStep - uEdge), cosStep);
                        col = maxX + skip;
                        curU += cosStep * skip;
                        curV += sinStep * skip;
                        dst = dstOff + skip;
                    }
                    int uLimit = 0;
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
                    int vLimit = 0;
                    if ((vLimit = jvm::idiv((curV + 1 - (height << 12) - sinStep), sinStep)) > col) {
                        col = vLimit;
                    }
                    while (col < 0) {
                        pixel = pixels[(curV >> 12) * width + (curU >> 12)];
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
                if (v >= 0 && v - (height << 12) < 0) {
                    if (curU < 0) {
                        skip = jvm::idiv((cosStep - curU - 1), cosStep);
                        col = maxX + skip;
                        curU += cosStep * skip;
                        dst = dstOff + skip;
                    }
                    int uLimit = 0;
                    if ((uLimit = jvm::idiv((curU + 1 - (width << 12) - cosStep), cosStep)) > col) {
                        col = uLimit;
                    }
                    while (col < 0) {
                        pixel = pixels[(v >> 12) * width + (curU >> 12)];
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
                int uLimit = 0;
                if ((uLimit = jvm::idiv((curU + 1 - (width << 12) - cosStep), cosStep)) > col) {
                    col = uLimit;
                }
                int vEdge = 0;
                if ((vEdge = curV - (height << 12)) >= 0) {
                    skip = jvm::idiv((sinStep - vEdge), sinStep);
                    col += skip;
                    curU += cosStep * skip;
                    curV += sinStep * skip;
                    dst += skip;
                }
                int vLimit = 0;
                if ((vLimit = jvm::idiv((curV - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = pixels[(curV >> 12) * width + (curU >> 12)];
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
                int uLimit = 0;
                if ((uLimit = jvm::idiv((curU + 1 - (width << 12) - cosStep), cosStep)) > col) {
                    col = uLimit;
                }
                if (curV < 0) {
                    skip = jvm::idiv((sinStep - curV - 1), sinStep);
                    col += skip;
                    curU += cosStep * skip;
                    curV += sinStep * skip;
                    dst += skip;
                }
                int vLimit = 0;
                if ((vLimit = jvm::idiv((curV + 1 - (height << 12) - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = pixels[(curV >> 12) * width + (curU >> 12)];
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
            if (u >= 0 && v >= 0 && u - (width << 12) < 0 && v - (height << 12) < 0) {
                while (col < 0) {
                    pixel = pixels[(v >> 12) * width + (u >> 12)];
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
            if (u >= 0 && u - (width << 12) < 0) {
                int vEdge = 0;
                if ((vEdge = curV - (height << 12)) >= 0) {
                    skip = jvm::idiv((sinStep - vEdge), sinStep);
                    col = maxX + skip;
                    curV += sinStep * skip;
                    dst = dstOff + skip;
                }
                int vLimit = 0;
                if ((vLimit = jvm::idiv((curV - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = pixels[(curV >> 12) * width + (u >> 12)];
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
            if (u >= 0 && u - (width << 12) < 0) {
                if (curV < 0) {
                    skip = jvm::idiv((sinStep - curV - 1), sinStep);
                    col = maxX + skip;
                    curV += sinStep * skip;
                    dst = dstOff + skip;
                }
                int vLimit = 0;
                if ((vLimit = jvm::idiv((curV + 1 - (height << 12) - sinStep), sinStep)) > col) {
                    col = vLimit;
                }
                while (col < 0) {
                    pixel = pixels[(curV >> 12) * width + (u >> 12)];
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

void SoftwareSprite::drawOutline(int rgb) {
    jvm::JArray<int> dest = jvm::JArray<int>(width * height);
    int destOff = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int src = pixels[destOff];
            if (src == 0) {
                if (x > 0 && pixels[destOff - 1] != 0) {
                    src = rgb;
                } else if (y > 0 && pixels[destOff - width] != 0) {
                    src = rgb;
                } else if (x < width - 1 && pixels[destOff + 1] != 0) {
                    src = rgb;
                } else if (y < height - 1 && pixels[destOff + width] != 0) {
                    src = rgb;
                }
            }
            dest[destOff++] = src;
        }
    }
    pixels = dest;
}

void SoftwareSprite::makeTarget() {
    SoftwareRaster::setSize(pixels, width, height);
}

void SoftwareSprite::drawRotatedFixed(int x, int y, double theta) {
    try {
        int sinTheta = jvm::d2i((std::sin(theta) * 65536.0));
        int cosTheta = jvm::d2i((std::cos(theta) * 65536.0));
        int sinStep = (sinTheta * 256) >> 8;
        int cosStep = (cosTheta * 256) >> 8;
        int u = sinStep * -10 + cosStep * -10 + 983040;
        int v = cosStep * -10 + 983040 - sinStep * -10;
        int dstOff = x + y * SoftwareRaster::width;
        for (int row = 0; row < 20; row++) {
            int dst = dstOff;
            int curU = u;
            int curV = v;
            for (int col = -20; col < 0; col++) {
                int pixel = pixels[(curU >> 16) + (curV >> 16) * width];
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

void SoftwareSprite::renderHorizontalFlip(int x, int y) {
    x += innerWidth - width - xOffset;
    y += yOffset;
    int dstOff = x + y * SoftwareRaster::width;
    int srcOff = width - 1;
    int h = height;
    int w = width;
    int dstStep = SoftwareRaster::width - w;
    int srcStep = w + w;
    int clip = 0;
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
        blitOpaqueReverse(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

void SoftwareSprite::renderAlpha(int x, int y, int alpha) {
    x += xOffset;
    y += yOffset;
    int dstOff = x + y * SoftwareRaster::width;
    int srcOff = 0;
    int h = height;
    int w = width;
    int dstStep = SoftwareRaster::width - w;
    int srcStep = 0;
    int clip = 0;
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
        drawAlpha(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep, alpha);
    }
}

void SoftwareSprite::render(int x, int y) {
    x += xOffset;
    y += yOffset;
    int dstOff = x + y * SoftwareRaster::width;
    int srcOff = 0;
    int h = height;
    int w = width;
    int dstStep = SoftwareRaster::width - w;
    int srcStep = 0;
    int clip = 0;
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
        blitOpaque(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

void SoftwareSprite::flipVertical() {
    jvm::JArray<int> flipped = jvm::JArray<int>(width * height);
    int dstOff = 0;
    for (int y = height - 1; y >= 0; y--) {
        for (int x = 0; x < width; x++) {
            flipped[dstOff++] = pixels[x + y * width];
        }
    }
    pixels = flipped;
    yOffset = innerHeight - height - yOffset;
}

void SoftwareSprite::renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, int zoom, jvm::JArray<int> lineStarts, jvm::JArray<int> lineWidths) {
    try {
        int centerX = -w / 2;
        int centerY = -h / 2;
        int sin1 = jvm::d2i((std::sin((double)theta / 326.11) * 65536.0));
        int cos1 = jvm::d2i((std::cos((double)theta / 326.11) * 65536.0));
        int sin = (sin1 * zoom) >> 8;
        int cos = (cos1 * zoom) >> 8;
        int originX = (anchorX << 16) + centerY * sin + centerX * cos;
        int originY = (anchorY << 16) + (centerY * cos - centerX * sin);
        int origin = x + y * SoftwareRaster::width;
        for (int iy = 0; iy < h; iy++) {
            int start = lineStarts[iy];
            int dstOff = origin + start;
            int dstX = originX + cos * start;
            int dstY = originY - sin * start;
            for (int ix = -lineWidths[iy]; ix < 0; ix++) {
                if (GlobalConfig::BILINEAR_MINIMAP) {
                    int x1 = dstX >> 16;
                    int y1 = dstY >> 16;
                    int x2 = x1 + 1;
                    int y2 = y1 + 1;
                    int sampleColor1 = pixels[x1 + y1 * width];
                    int sampleColor2 = pixels[x2 + y1 * width];
                    int sampleColor3 = pixels[x1 + y2 * width];
                    int sampleColor4 = pixels[x2 + y2 * width];
                    int x1Distance = (dstX >> 8) - (x1 << 8);
                    int y1Distance = (dstY >> 8) - (y1 << 8);
                    int x2Distance = (x2 << 8) - (dstX >> 8);
                    int y2Distance = (y2 << 8) - (dstY >> 8);
                    int sampleAlpha1 = x2Distance * y2Distance;
                    int sampleAlpha2 = x1Distance * y2Distance;
                    int sampleAlpha3 = x2Distance * y1Distance;
                    int sampleAlpha4 = x1Distance * y1Distance;
                    int red = (((sampleColor1 >> 16) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 16) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 16) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 16) & 0xff) * sampleAlpha4) & 0xff0000;
                    int green = ((((sampleColor1 >> 8) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 8) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 8) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 8) & 0xff) * sampleAlpha4) >> 8) & 0xff00;
                    int blue = ((sampleColor1 & 0xff) * sampleAlpha1 + (sampleColor2 & 0xff) * sampleAlpha2 + (sampleColor3 & 0xff) * sampleAlpha3 + (sampleColor4 & 0xff) * sampleAlpha4) >> 16;
                    SoftwareRaster::pixels[dstOff++] = red | green | blue;
                } else {
                    SoftwareRaster::pixels[dstOff++] = pixels[(dstX >> 16) + (dstY >> 16) * width];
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

void SoftwareSprite::trim() {
    if (width == innerWidth && height == innerHeight) {
        return;
    }
    jvm::JArray<int> trimmed = jvm::JArray<int>(innerWidth * innerHeight);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            trimmed[(y + yOffset) * innerWidth + x + xOffset] = pixels[y * width + x];
        }
    }
    pixels = trimmed;
    width = innerWidth;
    height = innerHeight;
    xOffset = 0;
    yOffset = 0;
}

void SoftwareSprite::drawClipped(int x, int y, jvm::JArray<int> clipStarts, jvm::JArray<int> clipWidths) {
    if (SoftwareRaster::clipBottom - SoftwareRaster::clipTop != clipStarts.length()) {
        throw jvm::IllegalStateException();
    }
    x += xOffset;
    y += yOffset;
    int srcOff = 0;
    int h = height;
    int w = width;
    int dstStep = SoftwareRaster::width - w;
    int srcStep = 0;
    int dstOff = x + y * SoftwareRaster::width;
    int clip = 0;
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
    int startRow = y - SoftwareRaster::clipTop;
    for (int row = startRow; row < startRow + h; row++) {
        int start = clipStarts[row];
        int visibleWidth = clipWidths[row];
        int remaining = w;
        int offset = 0;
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
        for (int i = -visibleWidth; i < 0; i++) {
            int pixel = pixels[srcOff++];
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

void SoftwareSprite::renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, jvm::JArray<int> lineStart, jvm::JArray<int> lineWidth) {
    try {
        int centerX = -w / 2;
        int centerY = -h / 2;
        int sin1 = jvm::d2i((std::sin((double)theta / 326.11) * 65536.0));
        int cos1 = jvm::d2i((std::cos((double)theta / 326.11) * 65536.0));
        int sin = (sin1 * 256) >> 8;
        int cos = (cos1 * 256) >> 8;
        int originX = (anchorX << 16) + centerY * sin + centerX * cos;
        int originY = (anchorY << 16) + (centerY * cos - centerX * sin);
        int origin = x + y * SoftwareRaster::width;
        for (int iy = 0; iy < h; iy++) {
            int start = lineStart[iy];
            int dstOff = origin + start;
            int dstX = originX + cos * start;
            int dstY = originY - sin * start;
            for (int ix = -lineWidth[iy]; ix < 0; ix++) {
                int color = pixels[(dstX >> 16) + (dstY >> 16) * width];
                if (color == 0) {
                    dstOff++;
                } else {
                    if (GlobalConfig::BILINEAR_MINIMAP) {
                        int x1 = dstX >> 16;
                        int y1 = dstY >> 16;
                        int x2 = x1 + 1;
                        int y2 = y1 + 1;
                        int sampleColor1 = pixels[x1 + y1 * width];
                        int sampleColor2 = pixels[x2 + y1 * width];
                        int sampleColor3 = pixels[x1 + y2 * width];
                        int sampleColor4 = pixels[x2 + y2 * width];
                        int x1Distance = (dstX >> 8) - (x1 << 8);
                        int y1Distance = (dstY >> 8) - (y1 << 8);
                        int x2Distance = (x2 << 8) - (dstX >> 8);
                        int y2Distance = (y2 << 8) - (dstY >> 8);
                        int sampleAlpha1 = x2Distance * y2Distance;
                        int sampleAlpha2 = x1Distance * y2Distance;
                        int sampleAlpha3 = x2Distance * y1Distance;
                        int sampleAlpha4 = x1Distance * y1Distance;
                        int red = (((sampleColor1 >> 16) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 16) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 16) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 16) & 0xff) * sampleAlpha4) & 0xff0000;
                        int green = ((((sampleColor1 >> 8) & 0xff) * sampleAlpha1 + ((sampleColor2 >> 8) & 0xff) * sampleAlpha2 + ((sampleColor3 >> 8) & 0xff) * sampleAlpha3 + ((sampleColor4 >> 8) & 0xff) * sampleAlpha4) >> 8) & 0xff00;
                        int blue = ((sampleColor1 & 0xff) * sampleAlpha1 + (sampleColor2 & 0xff) * sampleAlpha2 + (sampleColor3 & 0xff) * sampleAlpha3 + (sampleColor4 & 0xff) * sampleAlpha4) >> 16;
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

void SoftwareSprite::drawShadow(int rgb) {
    for (int y = height - 1; y > 0; y--) {
        int row = y * width;
        for (int x = width - 1; x > 0; x--) {
            if (pixels[x + row] == 0 && pixels[x + row - width - 1] != 0) {
                pixels[x + row] = rgb;
            }
        }
    }
}

void SoftwareSprite::renderAlpha(int x, int y, int scaledW, int scaledH, int alpha) {
    if ((scaledW <= 0) || (scaledH <= 0)) {
        return;
    }
    int srcW = width;
    int srcH = height;
    int srcX = 0;
    int srcY = 0;
    int fullW = innerWidth;
    int fullH = innerHeight;
    int xStep = jvm::idiv((fullW << 16), scaledW);
    int yStep = jvm::idiv((fullH << 16), scaledH);
    int dstOff = 0;
    if (xOffset > 0) {
        dstOff = jvm::idiv(((xOffset << 16) + xStep - 1), xStep);
        x += dstOff;
        srcX = dstOff * xStep - (xOffset << 16);
    }
    if (yOffset > 0) {
        dstOff = jvm::idiv(((yOffset << 16) + yStep - 1), yStep);
        y += dstOff;
        srcY = dstOff * yStep - (yOffset << 16);
    }
    if (srcW < fullW) {
        scaledW = jvm::idiv(((srcW << 16) + xStep - srcX - 1), xStep);
    }
    if (srcH < fullH) {
        scaledH = jvm::idiv(((srcH << 16) + yStep - srcY - 1), yStep);
    }
    dstOff = x + y * SoftwareRaster::width;
    int dstStep = SoftwareRaster::width - scaledW;
    if (y + scaledH > SoftwareRaster::clipBottom) {
        scaledH -= y + scaledH - SoftwareRaster::clipBottom;
    }
    int clip = 0;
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
    blitResizedAlpha(SoftwareRaster::pixels, pixels, srcX, srcY, dstOff, dstStep, scaledW, scaledH, xStep, yStep, srcW, alpha);
}

void SoftwareSprite::adjustRgb(int rAdj, int gAdj, int bAdj) {
    for (int i = 0; i < pixels.length(); i++) {
        int pixel = pixels[i];
        if (pixel != 0) {
            int r = (pixel >> 16) & 0xFF;
            r += rAdj;
            if (r < 1) {
                r = 1;
            } else if (r > 255) {
                r = 255;
            }
            int g = (pixel >> 8) & 0xFF;
            g += gAdj;
            if (g < 1) {
                g = 1;
            } else if (g > 255) {
                g = 255;
            }
            int b = pixel & 0xFF;
            b += bAdj;
            if (b < 1) {
                b = 1;
            } else if (b > 255) {
                b = 255;
            }
            pixels[i] = (r << 16) + (g << 8) + b;
        }
    }
}

void SoftwareSprite::renderResized(int x, int y, int width, int height) {
    if ((width <= 0) || (height <= 0)) {
        return;
    }
    int srcW = this->width;
    int srcH = this->height;
    int srcX = 0;
    int srcY = 0;
    int fullW = innerWidth;
    int fullH = innerHeight;
    int xStep = jvm::idiv((fullW << 16), width);
    int yStep = jvm::idiv((fullH << 16), height);
    int dstOff = 0;
    if (xOffset > 0) {
        dstOff = jvm::idiv(((xOffset << 16) + xStep - 1), xStep);
        x += dstOff;
        srcX = dstOff * xStep - (xOffset << 16);
    }
    if (yOffset > 0) {
        dstOff = jvm::idiv(((yOffset << 16) + yStep - 1), yStep);
        y += dstOff;
        srcY = dstOff * yStep - (yOffset << 16);
    }
    if (srcW < fullW) {
        width = jvm::idiv(((srcW << 16) + xStep - srcX - 1), xStep);
    }
    if (srcH < fullH) {
        height = jvm::idiv(((srcH << 16) + yStep - srcY - 1), yStep);
    }
    dstOff = x + y * SoftwareRaster::width;
    int dstStep = SoftwareRaster::width - width;
    if (y + height > SoftwareRaster::clipBottom) {
        height -= y + height - SoftwareRaster::clipBottom;
    }
    int clip = 0;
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
    drawResized(SoftwareRaster::pixels, pixels, srcX, srcY, dstOff, dstStep, width, height, xStep, yStep, srcW);
}

} // namespace rt4
