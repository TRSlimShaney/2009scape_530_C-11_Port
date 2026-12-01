// rt4/SoftwareFont.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SoftwareFont.h"

#include "rt4/Font.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftwareFont ----------------------------------------------------------

// client!dd.<init> ([B)V
SoftwareFont::SoftwareFont(jvm::JArray<jbyte> data) : Font(data) {
    this->pixels = jvm::JArray<jvm::JArray<jbyte> >(256);  // field initializer
}

// client!dd.<init> ([B[I[I[I[I[[B)V
SoftwareFont::SoftwareFont(jvm::JArray<jbyte> data, jvm::JArray<jint> xOffsets, jvm::JArray<jint> yOffsets, jvm::JArray<jint> innerWidths, jvm::JArray<jint> innerHeights, jvm::JArray<jvm::JArray<jbyte> > pixels) : Font(data, xOffsets, yOffsets, innerWidths, innerHeights) {
    this->pixels = jvm::JArray<jvm::JArray<jbyte> >(256);  // field initializer
    this->pixels = pixels;
}

SoftwareFont::~SoftwareFont() {
}

// client!dd.a ([I[BIIIIIII)V
void SoftwareFont::blit(jvm::JArray<jint> dest, jvm::JArray<jbyte> glyphPixels, jint color, jint srcOff, jint destOff, jint width, jint height, jint destStep, jint srcStep) {
    jint widthQuads = -(width >> 2);
    jint widthRemainder = -(width & 0x3);
    for (jint y = -height; y < 0; y++) {
        jint q = 0;
        for (q = widthQuads; q < 0; q++) {
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                dest[destOff++] = color;
            }
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                dest[destOff++] = color;
            }
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                dest[destOff++] = color;
            }
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                dest[destOff++] = color;
            }
        }
        for (q = widthRemainder; q < 0; q++) {
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                dest[destOff++] = color;
            }
        }
        destOff += destStep;
        srcOff += srcStep;
    }
}

// client!dd.a ([I[BIIIIIIIII[I[I)V
void SoftwareFont::blitMasked(jvm::JArray<jint> dest, jvm::JArray<jbyte> glyphPixels, jint glyphX, jint glyphY, jint width, jint height, jint color, jint srcOff, jint destOff, jint destStep, jint srcStep, jvm::JArray<jint> maskStarts, jvm::JArray<jint> maskWidths) {
    jint relX = glyphX - SoftwareRaster::clipLeft;
    jint relY = glyphY - SoftwareRaster::clipTop;
    for (jint row = relY; row < relY + height; row++) {
        jint maskStart = maskStarts[row];
        jint maskWidth = maskWidths[row];
        jint rowWidth = width;
        jint skip = 0;
        if (relX > maskStart) {
            skip = relX - maskStart;
            if (skip >= maskWidth) {
                srcOff += width + srcStep;
                destOff += width + destStep;
                continue;
            }
            maskWidth -= skip;
        } else {
            skip = maskStart - relX;
            if (skip >= width) {
                srcOff += width + srcStep;
                destOff += width + destStep;
                continue;
            }
            srcOff += skip;
            rowWidth = width - skip;
            destOff += skip;
        }
        skip = 0;
        if (rowWidth < maskWidth) {
            maskWidth = rowWidth;
        } else {
            skip = rowWidth - maskWidth;
        }
        for (jint col = -maskWidth; col < 0; col++) {
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                SoftwareRaster::pixels[destOff++] = color;
            }
        }
        srcOff += skip + srcStep;
        destOff += skip + destStep;
    }
}

// client!dd.a ([I[BIIIIIIII)V
void SoftwareFont::blitTransparent(jvm::JArray<jint> dest, jvm::JArray<jbyte> glyphPixels, jint color, jint srcOff, jint destOff, jint width, jint height, jint destStep, jint srcStep, jint alpha) {
    jint srcColor = ((((color & 0xFF00FF) * alpha) & -16711936) + (((color & 0xFF00) * alpha) & 0xFF0000)) >> 8;
    jint invAlpha = 256 - alpha;
    for (jint y = -height; y < 0; y++) {
        for (jint x = -width; x < 0; x++) {
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                jint destColor = dest[destOff];
                dest[destOff++] = (((((destColor & 0xFF00FF) * invAlpha) & -16711936) + (((destColor & 0xFF00) * invAlpha) & 0xFF0000)) >> 8) + srcColor;
            }
        }
        destOff += destStep;
        srcOff += srcStep;
    }
}

// client!jh.a (IILclient!ve;Lclient!ve;I)Lclient!dd;
jvm::Ref<SoftwareFont> SoftwareFont::load(jint fileId, jvm::Ref<Js5> fontJs5, jvm::Ref<Js5> spriteJs5) {
    return SpriteLoader::decode(spriteJs5, 0, fileId) ? SoftwareFont::createFont(fontJs5->fetchFile(fileId, 0)) : jvm::Ref<SoftwareFont>();
}

// client!j.a ([BI)Lclient!dd;
jvm::Ref<SoftwareFont> SoftwareFont::createFont(jvm::JArray<jbyte> data) {
    if (data == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<SoftwareFont> font = jvm::jnew<SoftwareFont>(data, SpriteLoader::xOffsets, SpriteLoader::yOffsets, SpriteLoader::innerWidths, SpriteLoader::innerHeights, SpriteLoader::pixels);
        SpriteLoader::clear();
        return font;
    }
}

// client!dd.a (IIIIIIIZ)V
void SoftwareFont::renderGlyphTransparent(jint glyphId, jint x, jint y, jint width, jint height, jint color, jint alpha) {
    jint destOff = x + y * SoftwareRaster::width;
    jint destStep = SoftwareRaster::width - width;
    jint srcStep = 0;
    jint srcOff = 0;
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
        srcStep = clip;
        destStep += clip;
    }
    if (x + width > SoftwareRaster::clipRight) {
        clip = x + width - SoftwareRaster::clipRight;
        width -= clip;
        srcStep += clip;
        destStep += clip;
    }
    if (width > 0 && height > 0) {
        SoftwareFont::blitTransparent(SoftwareRaster::pixels, this->pixels[glyphId], color, srcOff, destOff, width, height, destStep, srcStep, alpha);
    }
}

// client!dd.a (IIIIIIZ)V
void SoftwareFont::renderGlyph(jint glyphId, jint x, jint y, jint width, jint height, jint color) {
    jint destOff = x + y * SoftwareRaster::width;
    jint destStep = SoftwareRaster::width - width;
    jint srcStep = 0;
    jint srcOff = 0;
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
        srcStep = clip;
        destStep += clip;
    }
    if (x + width > SoftwareRaster::clipRight) {
        clip = x + width - SoftwareRaster::clipRight;
        width -= clip;
        srcStep += clip;
        destStep += clip;
    }
    if ((width <= 0) || (height <= 0)) {
        return;
    }
    if (SoftwareRaster::lineMaskStarts == nullptr) {
        SoftwareFont::blit(SoftwareRaster::pixels, this->pixels[glyphId], color, srcOff, destOff, width, height, destStep, srcStep);
    } else {
        SoftwareFont::blitMasked(SoftwareRaster::pixels, this->pixels[glyphId], x, y, width, height, color, srcOff, destOff, destStep, srcStep, SoftwareRaster::lineMaskStarts, SoftwareRaster::lineMaskWidths);
    }
}


} // namespace rt4
