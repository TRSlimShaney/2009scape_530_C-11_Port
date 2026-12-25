#include "rt4/WorldMapFont.h"

#include "platform/Text.h"
#include "rt4/GameShell.h"
#include "rt4/JagString.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// One Latin-1 byte per char, not UTF-8: a glyph is found by its position in it
jvm::String WorldMapFont::ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!\"\243$%^&*()-_=+[{]};:'@#~,<.>/\077\\| \304\313\317\326\334\344\353\357\366\374\377\337\301\300\311\310\315\314\323\322\332\331\341\340\351\350\355\354\363\362\372\371\302\312\316\324\333\342\352\356\364\373\306\346";
int WorldMapFont::ALPHABET_SIZE;
jvm::JArray<int> WorldMapFont::CHAR_INDEXES;

WorldMapFont::WorldMapFont(int size, bool bold, jvm::Ref<jext::java_awt_Component> component) {
    data = jvm::JArray<int8_t>(100000);
    dataIndex = ALPHABET_SIZE * 9;
    grayscale = false;
    jvm::Ref<jext::java_awt_Font> font = jvm::jnew<jext::java_awt_Font>(jvm::String("Helvetica"), jext::java_awt_Font::BOLD, size);
    jvm::Ref<jext::java_awt_FontMetrics> boldMetrics = component->getFontMetrics(font);
    int i = 0;
    for (i = 0; i < ALPHABET_SIZE; i++) {
        preRenderGlyph(font, boldMetrics, jvm::charAt(ALPHABET, i), i, false);
    }
    if (grayscale) {
        dataIndex = ALPHABET_SIZE * 9;
        grayscale = false;
        font = jvm::jnew<jext::java_awt_Font>(jvm::String("Helvetica"), jext::java_awt_Font::PLAIN, size);
        boldMetrics = component->getFontMetrics(font);
        for (i = 0; i < ALPHABET_SIZE; i++) {
            preRenderGlyph(font, boldMetrics, jvm::charAt(ALPHABET, i), i, false);
        }
        if (!grayscale) {
            dataIndex = ALPHABET_SIZE * 9;
            grayscale = false;
            for (i = 0; i < ALPHABET_SIZE; i++) {
                preRenderGlyph(font, boldMetrics, jvm::charAt(ALPHABET, i), i, true);
            }
        }
    }
    jvm::JArray<int8_t> trimmedData = jvm::JArray<int8_t>(dataIndex);
    for (int j = 0; j < dataIndex; j++) {
        trimmedData[j] = data[j];
    }
    data = trimmedData;
}

WorldMapFont::~WorldMapFont() {
}

void WorldMapFont::renderString(jvm::Ref<JagString> s, int x, int y, int color, bool shadow) {
    if (grayscale || (color == 0)) {
        shadow = false;
    }
    for (int i = 0; i < s->length(); i++) {
        int index = CHAR_INDEXES[s->charAt(i)];
        if (shadow) {
            renderGlyph(index, x + 1, y, 1, data);
            renderGlyph(index, x, y + 1, 1, data);
        }
        renderGlyph(index, x, y, color, data);
        x += data[index + 7];
    }
}

int WorldMapFont::getLineHeight() {
    return data[8] - 1;
}

void WorldMapFont::renderGlyphGrayscale(jvm::JArray<int> dest, jvm::JArray<int8_t> src, int color, int srcIndex, int destIndex, int w, int h, int destStride, int srcStride) {
    for (int y = -h; y < 0; y++) {
        for (int x = -w; x < 0; x++) {
            int intensity = src[srcIndex++] & 0xFF;
            if (intensity <= 30) {
                destIndex++;
            } else if (intensity >= 230) {
                dest[destIndex++] = color;
            } else {
                int backgroundColor = dest[destIndex];
                dest[destIndex++] = ((((color & 0xFF00FF) * intensity + (backgroundColor & 0xFF00FF) * (256 - intensity)) & -16711936) + (((color & 0xFF00) * intensity + (backgroundColor & 0xFF00) * (256 - intensity)) & 0xFF0000)) >> 8;
            }
        }
        destIndex += destStride;
        srcIndex += srcStride;
    }
}

void WorldMapFont::renderGlyph(int index, int x, int y, int color, jvm::JArray<int8_t> src) {
    int drawX = x + src[index + 5];
    int drawY = y - src[index + 6];
    int width = (int)src[index + 3];
    int height = (int)src[index + 4];
    int srcIndex = src[index] * 16384 + src[index + 1] * 128 + src[index + 2];
    int destIndex = drawX + drawY * SoftwareRaster::width;
    int destStride = SoftwareRaster::width - width;
    int srcStride = 0;
    int clip = 0;
    if (drawY < SoftwareRaster::clipTop) {
        clip = SoftwareRaster::clipTop - drawY;
        height -= clip;
        drawY = SoftwareRaster::clipTop;
        srcIndex += clip * width;
        destIndex += clip * SoftwareRaster::width;
    }
    if (drawY + height >= SoftwareRaster::clipBottom) {
        height -= drawY + height + 1 - SoftwareRaster::clipBottom;
    }
    if (drawX < SoftwareRaster::clipLeft) {
        clip = SoftwareRaster::clipLeft - drawX;
        width -= clip;
        drawX = SoftwareRaster::clipLeft;
        srcIndex += clip;
        destIndex += clip;
        srcStride = clip;
        destStride += clip;
    }
    if (drawX + width >= SoftwareRaster::clipRight) {
        clip = drawX + width + 1 - SoftwareRaster::clipRight;
        width -= clip;
        srcStride += clip;
        destStride += clip;
    }
    if ((width <= 0) || (height <= 0)) {
        return;
    }
    if (grayscale) {
        renderGlyphGrayscale(SoftwareRaster::pixels, src, color, srcIndex, destIndex, width, height, destStride, srcStride);
    } else {
        renderGlyphMono(SoftwareRaster::pixels, src, color, srcIndex, destIndex, width, height, destStride, srcStride);
    }
}

void WorldMapFont::renderGlyphMono(jvm::JArray<int> dest, jvm::JArray<int8_t> src, int color, int srcIndex, int destIndex, int w, int h, int destStride, int srcStride) {
    int widthQuads = -(w >> 2);
    int widthRemainder = -(w & 0x3);
    for (int y = -h; y < 0; y++) {
        int q = 0;
        for (q = widthQuads; q < 0; q++) {
            if (src[srcIndex++] == 0) {
                destIndex++;
            } else {
                dest[destIndex++] = color;
            }
            if (src[srcIndex++] == 0) {
                destIndex++;
            } else {
                dest[destIndex++] = color;
            }
            if (src[srcIndex++] == 0) {
                destIndex++;
            } else {
                dest[destIndex++] = color;
            }
            if (src[srcIndex++] == 0) {
                destIndex++;
            } else {
                dest[destIndex++] = color;
            }
        }
        for (q = widthRemainder; q < 0; q++) {
            if (src[srcIndex++] == 0) {
                destIndex++;
            } else {
                dest[destIndex++] = color;
            }
        }
        destIndex += destStride;
        srcIndex += srcStride;
    }
}

void WorldMapFont::renderStringCenter(jvm::Ref<JagString> text, int x, int y, int color) {
    int halfWidth = getStringWidth(text) / 2;
    int ascent = getAscent();
    if (x - halfWidth <= SoftwareRaster::clipRight && (x + halfWidth >= SoftwareRaster::clipLeft && (y - ascent <= SoftwareRaster::clipBottom && y >= 0))) {
        renderString(text, x - halfWidth, y, color, true);
    }
}

void WorldMapFont::preRenderGlyph(jvm::Ref<jext::java_awt_Font> font, jvm::Ref<jext::java_awt_FontMetrics> metrics, uint16_t ch, int glyphIndex, bool doubleRender) {
    int charWidth = metrics->charWidth(ch);
    int advanceWidth = charWidth;
    if (doubleRender) {
        if (ch == '/') {
            doubleRender = false;
        }
        if (ch == 'f' || ch == 't' || ch == 'w' || ch == 'v' || ch == 'k' || ch == 'x' || ch == 'y' || ch == 'A' || ch == 'V' || ch == 'W') {
            charWidth++;
        }
    }
    int maxAscent = metrics->getMaxAscent();
    int totalHeight = metrics->getMaxAscent() + metrics->getMaxDescent();
    int lineHeight = metrics->getHeight();
    // Java draws the character in white on a black charWidth x totalHeight image and grabs its
    // pixels; here the glyph's mask gives them (AWT's text is not antialiased: 0 or 255)
    JArray<int> pixels(charWidth * totalHeight);
    std::vector<uint8_t> mask;
    int maskWidth, maskHeight, baseline;
    if (platform::renderText(font->name, font->style, font->size, jvm::newStringLatin1(JArray<int8_t>{jvm::i2b(ch)}), mask, maskWidth, maskHeight, baseline)) {
        for (int pass = 0; pass < (doubleRender ? 2 : 1); pass++) {
            for (int y = 0; y < maskHeight; y++) {
                int destY = y + maxAscent - baseline;
                for (int x = 0; x < maskWidth && x + pass < charWidth; x++) {
                    if (destY >= 0 && destY < totalHeight && mask[y * maskWidth + x] >= 128) {
                        pixels[destY * charWidth + x + pass] = 0xFFFFFF;
                    }
                }
            }
        }
    }
    int minX = 0;
    int minY = 0;
    int maxX = charWidth;
    int maxY = totalHeight;
    int row;
    int col;
    int pixel;
    for (row = 0; row < totalHeight; row++) {
        for (col = 0; col < charWidth; col++) {
            pixel = pixels[col + row * charWidth];
            if ((pixel & 0xFFFFFF) != 0) {
                minY = row;
                goto foundMinY;
            }
        }
    }
foundMinY:
    for (row = 0; row < charWidth; row++) {
        for (col = 0; col < totalHeight; col++) {
            pixel = pixels[row + col * charWidth];
            if ((pixel & 0xFFFFFF) != 0) {
                minX = row;
                goto foundMinX;
            }
        }
    }
foundMinX:
    for (row = totalHeight - 1; row >= 0; row--) {
        for (col = 0; col < charWidth; col++) {
            pixel = pixels[col + row * charWidth];
            if ((pixel & 0xFFFFFF) != 0) {
                maxY = row + 1;
                goto foundMaxY;
            }
        }
    }
foundMaxY:
    for (row = charWidth - 1; row >= 0; row--) {
        for (col = 0; col < totalHeight; col++) {
            pixel = pixels[row + col * charWidth];
            if ((pixel & 0xFFFFFF) != 0) {
                maxX = row + 1;
                goto foundMaxX;
            }
        }
    }
foundMaxX:
    data[glyphIndex * 9] = jvm::i2b(dataIndex / 16384);
    data[glyphIndex * 9 + 1] = jvm::i2b(dataIndex / 128 & 0x7F);
    data[glyphIndex * 9 + 2] = jvm::i2b(dataIndex & 0x7F);
    data[glyphIndex * 9 + 3] = jvm::i2b(maxX - minX);
    data[glyphIndex * 9 + 4] = jvm::i2b(maxY - minY);
    data[glyphIndex * 9 + 5] = jvm::i2b(minX);
    data[glyphIndex * 9 + 6] = jvm::i2b(maxAscent - minY);
    data[glyphIndex * 9 + 7] = jvm::i2b(advanceWidth);
    data[glyphIndex * 9 + 8] = jvm::i2b(lineHeight);
    for (row = minY; row < maxY; row++) {
        for (col = minX; col < maxX; col++) {
            pixel = pixels[col + row * charWidth] & 0xFF;
            if (pixel > 30 && pixel < 230) {
                grayscale = true;
            }
            data[dataIndex++] = jvm::i2b(pixel);
        }
    }
}

int WorldMapFont::getStringWidth(jvm::Ref<JagString> text) {
    int width = 0;
    for (int i = 0; i < text->length(); i++) {
        if (text->charAt(i) == 64 && i + 4 < text->length() && text->charAt(i + 4) == 64) {
            i += 4;
        } else if (text->charAt(i) == 126 && i + 4 < text->length() && text->charAt(i + 4) == 126) {
            i += 4;
        } else {
            width += data[CHAR_INDEXES[text->charAt(i)] + 7];
        }
    }
    return width;
}

int WorldMapFont::getAscent() {
    return (int)data[6];
}

// static initializers, in Java's textual order
void WorldMapFont::clinit() {
    ALPHABET_SIZE = jvm::length(ALPHABET);
    CHAR_INDEXES = jvm::JArray<int>(256);
    {
        for (int i = 0; i < 256; i++) {
            int charIndex = jvm::indexOfChar(ALPHABET, i);
            if (charIndex == -1) {
                charIndex = 74;
            }
            WorldMapFont::CHAR_INDEXES[i] = charIndex * 9;
        }
    }
}

} // namespace rt4
