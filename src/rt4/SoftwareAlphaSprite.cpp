// rt4/SoftwareAlphaSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SoftwareAlphaSprite.h"

#include <cmath>

#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftwareAlphaSprite ---------------------------------------------------

// client!am.<init> (IIIIII[I)V
SoftwareAlphaSprite::SoftwareAlphaSprite(jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels) : SoftwareSprite(innerWidth, innerHeight, xOffset, yOffset, width, height, pixels) {
}

SoftwareAlphaSprite::~SoftwareAlphaSprite() {
}

// client!am.b ([I[IIIIIIIIIIII)V
void SoftwareAlphaSprite::blitAlphaScaledWithOpacity(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcX, jint srcY, jint dstOff, jint dstStep, jint w, jint h, jint xStep, jint yStep, jint srcWidth, jint opacity) {
    jint startSrcX = srcX;
    for (jint row = -h; row < 0; row++) {
        jint srcRow = (srcY >> 16) * srcWidth;
        for (jint col = -w; col < 0; col++) {
            jint pixel = src[(srcX >> 16) + srcRow];
            jint dstPixel = dst[dstOff];
            jint alpha = ((jvm::iushr(pixel, 24)) * opacity) >> 8;
            jint invAlpha = 256 - alpha;
            dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

// client!am.c ([I[IIIIIIII)V
void SoftwareAlphaSprite::blitAlphaFlipped(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint w, jint h, jint dstStep, jint srcStep) {
    jint negW = -w;
    for (jint row = -h; row < 0; row++) {
        for (jint col = negW; col < 0; col++) {
            jint pixel = src[srcOff--];
            jint alpha = jvm::iushr(pixel, 24);
            if (alpha == 0) {
                dstOff++;
            } else {
                jint invAlpha = 256 - alpha;
                jint dstPixel = dst[dstOff];
                dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!am.d ([I[IIIIIIII)V
void SoftwareAlphaSprite::blitAlpha(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint w, jint h, jint dstStep, jint srcStep) {
    jint negW = -w;
    for (jint row = -h; row < 0; row++) {
        for (jint col = negW; col < 0; col++) {
            jint pixel = src[srcOff++];
            jint alpha = jvm::iushr(pixel, 24);
            if (alpha == 0) {
                dstOff++;
            } else {
                jint invAlpha = 256 - alpha;
                jint dstPixel = dst[dstOff];
                dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            }
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!am.b ([I[IIIIIIIII)V
void SoftwareAlphaSprite::blitAlphaWithOpacity(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcOff, jint dstOff, jint w, jint h, jint dstStep, jint srcStep, jint opacity) {
    for (jint row = -h; row < 0; row++) {
        for (jint col = -w; col < 0; col++) {
            jint alpha = ((jvm::iushr(src[srcOff], 24)) * opacity) >> 8;
            jint invAlpha = 256 - alpha;
            jint pixel = src[srcOff++];
            jint dstPixel = dst[dstOff];
            dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
        }
        dstOff += dstStep;
        srcOff += srcStep;
    }
}

// client!am.b ([I[IIIIIIIIIII)V
void SoftwareAlphaSprite::blitAlphaScaled(jvm::JArray<jint> dst, jvm::JArray<jint> src, jint srcX, jint srcY, jint dstOff, jint dstStep, jint w, jint h, jint xStep, jint yStep, jint srcWidth) {
    jint startSrcX = srcX;
    for (jint row = -h; row < 0; row++) {
        jint srcRow = (srcY >> 16) * srcWidth;
        for (jint col = -w; col < 0; col++) {
            jint pixel = src[(srcX >> 16) + srcRow];
            jint alpha = jvm::iushr(pixel, 24);
            if (alpha == 0) {
                dstOff++;
            } else {
                jint invAlpha = 256 - alpha;
                jint dstPixel = dst[dstOff];
                dst[dstOff++] = jvm::iushr((((pixel & 0xFF00FF) * alpha + (dstPixel & 0xFF00FF) * invAlpha) & -16711936) + (((pixel & 0xFF00) * alpha + (dstPixel & 0xFF00) * invAlpha) & 0xFF0000), 8);
            }
            srcX += xStep;
        }
        srcY += yStep;
        srcX = startSrcX;
        dstOff += dstStep;
    }
}

// client!am.a (IIIIIIDI)V
void SoftwareAlphaSprite::drawRotatedFixed(jint x, jint y, jdouble theta) {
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
                jint dstPixel = SoftwareRaster::pixels[dst];
                jint alpha = jvm::iushr(pixel, 24);
                jint invAlpha = 256 - alpha;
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

// client!am.e (II)V
void SoftwareAlphaSprite::render(jint x, jint y) {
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
        SoftwareAlphaSprite::blitAlpha(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

// client!am.c (II)V
void SoftwareAlphaSprite::drawPixels(jint x, jint y) {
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
        SoftwareAlphaSprite::blitAlpha(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

// client!am.a (IIIIII)V
void SoftwareAlphaSprite::drawRotatedScaled(jint x, jint y, jint pivotX, jint pivotY, jint angle, jint zoom) {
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
    jint dstPixel = 0;
    jint alpha = 0;
    jint invAlpha = 0;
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
            if (u >= 0 && v >= 0 && u - (this->width << 12) < 0 && v - (this->height << 12) < 0) {
                while (col < 0) {
                    pixel = this->pixels[(v >> 12) * this->width + (u >> 12)];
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

// client!am.a (IIIIIIII[I[I)V
void SoftwareAlphaSprite::renderRotated(jint x, jint y, jint w, jint h, jint anchorX, jint anchorY, jint theta, jint zoom, jvm::JArray<jint> lineStarts, jvm::JArray<jint> lineWidths) {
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
                jint pixel = this->pixels[(dstX >> 16) + (dstY >> 16) * this->width];
                jint dstPixel = SoftwareRaster::pixels[dstOff];
                jint alpha = jvm::iushr(pixel, 24);
                jint invAlpha = 256 - alpha;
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

// client!am.b (IIIIIIII[I[I)V
void SoftwareAlphaSprite::renderRotated(jint x, jint y, jint w, jint h, jint anchorX, jint anchorY, jint theta, jvm::JArray<jint> lineStart, jvm::JArray<jint> lineWidth) {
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
                jint pixel = this->pixels[(dstX >> 16) + (dstY >> 16) * this->width];
                jint dstPixel = SoftwareRaster::pixels[dstOff];
                jint alpha = jvm::iushr(pixel, 24);
                jint invAlpha = 256 - alpha;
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

// client!am.b (IIIII)V
void SoftwareAlphaSprite::renderAlpha(jint x, jint y, jint scaledW, jint scaledH, jint opacity) {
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
    SoftwareAlphaSprite::blitAlphaScaledWithOpacity(SoftwareRaster::pixels, this->pixels, srcX, srcY, dstOff, dstStep, scaledW, scaledH, xStep, yStep, srcW, opacity);
}

// client!am.a (IIII)V
void SoftwareAlphaSprite::renderResized(jint x, jint y, jint width, jint height) {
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
    SoftwareAlphaSprite::blitAlphaScaled(SoftwareRaster::pixels, this->pixels, srcX, srcY, dstOff, dstStep, width, height, xStep, yStep, srcW);
}

// client!am.d (II)V
void SoftwareAlphaSprite::renderHorizontalFlip(jint x, jint y) {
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
        SoftwareAlphaSprite::blitAlphaFlipped(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep);
    }
}

// client!am.a (III)V
void SoftwareAlphaSprite::renderAlpha(jint x, jint y, jint alpha) {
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
        SoftwareAlphaSprite::blitAlphaWithOpacity(SoftwareRaster::pixels, this->pixels, srcOff, dstOff, w, h, dstStep, srcStep, alpha);
    }
}


} // namespace rt4
