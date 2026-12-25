#include "rt4/SoftwareAlphaSprite.h"

#include <cmath>

#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SoftwareAlphaSprite::SoftwareAlphaSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int> pixels) : SoftwareSprite(innerWidth, innerHeight, xOffset, yOffset, width, height, pixels) {
}

SoftwareAlphaSprite::~SoftwareAlphaSprite() {
}

void SoftwareAlphaSprite::blitAlphaScaledWithOpacity(jvm::JArray<int> dst, jvm::JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int w, int h, int xStep, int yStep, int srcWidth, int opacity) {
    int startSrcX = srcX;
    for (int row = -h; row < 0; row++) {
        int srcRow = (srcY >> 16) * srcWidth;
        for (int col = -w; col < 0; col++) {
            int pixel = src[(srcX >> 16) + srcRow];
            int dstPixel = dst[dstOff];
            int alpha = ((jvm::iushr(pixel, 24)) * opacity) >> 8;
            int invAlpha = 256 - alpha;
            dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

void SoftwareAlphaSprite::blitAlphaFlipped(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep) {
    int negW = -w;
    for (int row = -h; row < 0; row++) {
        for (int col = negW; col < 0; col++) {
            int pixel = src[srcOff--];
            int alpha = jvm::iushr(pixel, 24);
            if (alpha == 0) {
                dstOff++;
            } else {
                int invAlpha = 256 - alpha;
                int dstPixel = dst[dstOff];
                dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

void SoftwareAlphaSprite::blitAlpha(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep) {
    int negW = -w;
    for (int row = -h; row < 0; row++) {
        for (int col = negW; col < 0; col++) {
            int pixel = src[srcOff++];
            int alpha = jvm::iushr(pixel, 24);
            if (alpha == 0) {
                dstOff++;
            } else {
                int invAlpha = 256 - alpha;
                int dstPixel = dst[dstOff];
                dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

void SoftwareAlphaSprite::blitAlphaWithOpacity(jvm::JArray<int> dst, jvm::JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep, int opacity) {
    for (int row = -h; row < 0; row++) {
        for (int col = -w; col < 0; col++) {
            int alpha = ((jvm::iushr(src[srcOff], 24)) * opacity) >> 8;
            int invAlpha = 256 - alpha;
            int pixel = src[srcOff++];
            int dstPixel = dst[dstOff];
            dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

void SoftwareAlphaSprite::blitAlphaScaled(jvm::JArray<int> dst, jvm::JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int w, int h, int xStep, int yStep, int srcWidth) {
    int startSrcX = srcX;
    for (int row = -h; row < 0; row++) {
        int srcRow = (srcY >> 16) * srcWidth;
        for (int col = -w; col < 0; col++) {
            int pixel = src[(srcX >> 16) + srcRow];
            int alpha = jvm::iushr(pixel, 24);
            if (alpha == 0) {
                dstOff++;
            } else {
                int invAlpha = 256 - alpha;
                int dstPixel = dst[dstOff];
                dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            }
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

void SoftwareAlphaSprite::drawRotatedFixed(int x, int y, double theta) {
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
                int dstPixel = SoftwareRaster::pixels[dst];
                int alpha = jvm::iushr(pixel, 24);
                int invAlpha = 256 - alpha;
                SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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

void SoftwareAlphaSprite::render(int x, int y) {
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
        blitAlpha(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

void SoftwareAlphaSprite::drawPixels(int x, int y) {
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
        blitAlpha(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

void SoftwareAlphaSprite::drawRotatedScaled(int x, int y, int pivotX, int pivotY, int angle, int zoom) {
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
    int dstPixel = 0;
    int alpha = 0;
    int invAlpha = 0;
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
                            dstPixel = SoftwareRaster::pixels[dst];
                            alpha = jvm::iushr(pixel, 24);
                            invAlpha = 256 - alpha;
                            SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                        dstPixel = SoftwareRaster::pixels[dst];
                        alpha = jvm::iushr(pixel, 24);
                        invAlpha = 256 - alpha;
                        SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                        dstPixel = SoftwareRaster::pixels[dst];
                        alpha = jvm::iushr(pixel, 24);
                        invAlpha = 256 - alpha;
                        SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                        dstPixel = SoftwareRaster::pixels[dst];
                        alpha = jvm::iushr(pixel, 24);
                        invAlpha = 256 - alpha;
                        SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                    dstPixel = SoftwareRaster::pixels[dst];
                    alpha = jvm::iushr(pixel, 24);
                    invAlpha = 256 - alpha;
                    SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                    dstPixel = SoftwareRaster::pixels[dst];
                    alpha = jvm::iushr(pixel, 24);
                    invAlpha = 256 - alpha;
                    SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                    dstPixel = SoftwareRaster::pixels[dst];
                    alpha = jvm::iushr(pixel, 24);
                    invAlpha = 256 - alpha;
                    SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                    dstPixel = SoftwareRaster::pixels[dst];
                    alpha = jvm::iushr(pixel, 24);
                    invAlpha = 256 - alpha;
                    SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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
                    dstPixel = SoftwareRaster::pixels[dst];
                    alpha = jvm::iushr(pixel, 24);
                    invAlpha = 256 - alpha;
                    SoftwareRaster::pixels[dst++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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

void SoftwareAlphaSprite::renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, int zoom, jvm::JArray<int> lineStarts, jvm::JArray<int> lineWidths) {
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
                int pixel = pixels[(dstX >> 16) + (dstY >> 16) * width];
                int dstPixel = SoftwareRaster::pixels[dstOff];
                int alpha = jvm::iushr(pixel, 24);
                int invAlpha = 256 - alpha;
                SoftwareRaster::pixels[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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

void SoftwareAlphaSprite::renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, jvm::JArray<int> lineStart, jvm::JArray<int> lineWidth) {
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
                int pixel = pixels[(dstX >> 16) + (dstY >> 16) * width];
                int dstPixel = SoftwareRaster::pixels[dstOff];
                int alpha = jvm::iushr(pixel, 24);
                int invAlpha = 256 - alpha;
                SoftwareRaster::pixels[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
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

void SoftwareAlphaSprite::renderAlpha(int x, int y, int scaledW, int scaledH, int opacity) {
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
    blitAlphaScaledWithOpacity(SoftwareRaster::pixels, pixels, srcX, srcY, dstOff, dstStep, scaledW, scaledH, xStep, yStep, srcW, opacity);
}

void SoftwareAlphaSprite::renderResized(int x, int y, int width, int height) {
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
    blitAlphaScaled(SoftwareRaster::pixels, pixels, srcX, srcY, dstOff, dstStep, width, height, xStep, yStep, srcW);
}

void SoftwareAlphaSprite::renderHorizontalFlip(int x, int y) {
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
        blitAlphaFlipped(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

void SoftwareAlphaSprite::renderAlpha(int x, int y, int alpha) {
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
        blitAlphaWithOpacity(SoftwareRaster::pixels, pixels, srcOff, dstOff, w, h, dstStep, srcStep, alpha);
    }
}

} // namespace rt4
