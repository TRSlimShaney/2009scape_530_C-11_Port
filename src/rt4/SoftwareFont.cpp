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

SoftwareFont::SoftwareFont(jvm::JArray<int8_t> data) : Font(data) {
    pixels = jvm::JArray<jvm::JArray<int8_t> >(256);
}

SoftwareFont::SoftwareFont(jvm::JArray<int8_t> data, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets, jvm::JArray<int> innerWidths, jvm::JArray<int> innerHeights, jvm::JArray<jvm::JArray<int8_t> > pixels) : Font(data, xOffsets, yOffsets, innerWidths, innerHeights) {
    this->pixels = jvm::JArray<jvm::JArray<int8_t> >(256);
    this->pixels = pixels;
}

SoftwareFont::~SoftwareFont() {
}

void SoftwareFont::blit(jvm::JArray<int> dest, jvm::JArray<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep) {
    int widthQuads = -(width >> 2);
    int widthRemainder = -(width & 0x3);
    for (int y = -height; y < 0; y++) {
        int q = 0;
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

void SoftwareFont::blitMasked(jvm::JArray<int> dest, jvm::JArray<int8_t> glyphPixels, int glyphX, int glyphY, int width, int height, int color, int srcOff, int destOff, int destStep, int srcStep, jvm::JArray<int> maskStarts, jvm::JArray<int> maskWidths) {
    int relX = glyphX - SoftwareRaster::clipLeft;
    int relY = glyphY - SoftwareRaster::clipTop;
    for (int row = relY; row < relY + height; row++) {
        int maskStart = maskStarts[row];
        int maskWidth = maskWidths[row];
        int rowWidth = width;
        int skip = 0;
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
        for (int col = -maskWidth; col < 0; col++) {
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

void SoftwareFont::blitTransparent(jvm::JArray<int> dest, jvm::JArray<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep, int alpha) {
    int srcColor = ((((color & 0xFF00FF) * alpha) & -16711936) + (((color & 0xFF00) * alpha) & 0xFF0000)) >> 8;
    int invAlpha = 256 - alpha;
    for (int y = -height; y < 0; y++) {
        for (int x = -width; x < 0; x++) {
            if (glyphPixels[srcOff++] == 0) {
                destOff++;
            } else {
                int destColor = dest[destOff];
                dest[destOff++] = (((((destColor & 0xFF00FF) * invAlpha) & -16711936) + (((destColor & 0xFF00) * invAlpha) & 0xFF0000)) >> 8) + srcColor;
            }
        }
        destOff += destStep;
        srcOff += srcStep;
    }
}

jvm::Ref<SoftwareFont> SoftwareFont::load(int fileId, jvm::Ref<Js5> fontJs5, jvm::Ref<Js5> spriteJs5) {
    return SpriteLoader::decode(spriteJs5, 0, fileId) ? createFont(fontJs5->fetchFile(fileId, 0)) : jvm::Ref<SoftwareFont>();
}

jvm::Ref<SoftwareFont> SoftwareFont::createFont(jvm::JArray<int8_t> data) {
    if (data == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<SoftwareFont> font = jvm::jnew<SoftwareFont>(data, SpriteLoader::xOffsets, SpriteLoader::yOffsets, SpriteLoader::innerWidths, SpriteLoader::innerHeights, SpriteLoader::pixels);
        SpriteLoader::clear();
        return font;
    }
}

void SoftwareFont::renderGlyphTransparent(int glyphId, int x, int y, int width, int height, int color, int alpha) {
    int destOff = x + y * SoftwareRaster::width;
    int destStep = SoftwareRaster::width - width;
    int srcStep = 0;
    int srcOff = 0;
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
        blitTransparent(SoftwareRaster::pixels, pixels[glyphId], color, srcOff, destOff, width, height, destStep, srcStep, alpha);
    }
}

void SoftwareFont::renderGlyph(int glyphId, int x, int y, int width, int height, int color) {
    int destOff = x + y * SoftwareRaster::width;
    int destStep = SoftwareRaster::width - width;
    int srcStep = 0;
    int srcOff = 0;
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
        blit(SoftwareRaster::pixels, pixels[glyphId], color, srcOff, destOff, width, height, destStep, srcStep);
    } else {
        blitMasked(SoftwareRaster::pixels, pixels[glyphId], x, y, width, height, color, srcOff, destOff, destStep, srcStep, SoftwareRaster::lineMaskStarts, SoftwareRaster::lineMaskWidths);
    }
}

} // namespace rt4
