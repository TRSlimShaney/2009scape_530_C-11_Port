// rt4/WorldMapFont.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/WorldMapFont.h"

#include "rt4/GameShell.h"
#include "rt4/JagString.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- WorldMapFont ----------------------------------------------------------

jvm::String WorldMapFont::ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!\"\302\243$%^&*()-_=+[{]};:'@#~,<.>/\077\\| \303\204\303\213\303\217\303\226\303\234\303\244\303\253\303\257\303\266\303\274\303\277\303\237\303\201\303\200\303\211\303\210\303\215\303\214\303\223\303\222\303\232\303\231\303\241\303\240\303\251\303\250\303\255\303\254\303\263\303\262\303\272\303\271\303\202\303\212\303\216\303\224\303\233\303\242\303\252\303\256\303\264\303\273\303\206\303\246";
jint WorldMapFont::ALPHABET_SIZE;
jvm::JArray<jint> WorldMapFont::CHAR_INDEXES;

// client!fd.<init> (IZLjava/awt/Component;)V
WorldMapFont::WorldMapFont(jint size, jboolean bold, jvm::Ref<jext::java_awt_Component> component) {
    this->data = jvm::JArray<jbyte>(100000);  // field initializer
    this->dataIndex = WorldMapFont::ALPHABET_SIZE * 9;
    this->grayscale = false;
    jvm::Ref<jext::java_awt_Font> font = jvm::jnew<jext::java_awt_Font>(jvm::String("Helvetica"), jext::java_awt_Font::BOLD, size);
    jvm::Ref<jext::java_awt_FontMetrics> boldMetrics = component->getFontMetrics(font);
    jint i = 0;
    for (i = 0; i < WorldMapFont::ALPHABET_SIZE; i++) {
        this->preRenderGlyph(font, boldMetrics, jvm::charAt(WorldMapFont::ALPHABET, i), i, false);
    }
    if (this->grayscale) {
        this->dataIndex = WorldMapFont::ALPHABET_SIZE * 9;
        this->grayscale = false;
        font = jvm::jnew<jext::java_awt_Font>(jvm::String("Helvetica"), jext::java_awt_Font::PLAIN, size);
        boldMetrics = component->getFontMetrics(font);
        for (i = 0; i < WorldMapFont::ALPHABET_SIZE; i++) {
            this->preRenderGlyph(font, boldMetrics, jvm::charAt(WorldMapFont::ALPHABET, i), i, false);
        }
        if (!this->grayscale) {
            this->dataIndex = WorldMapFont::ALPHABET_SIZE * 9;
            this->grayscale = false;
            for (i = 0; i < WorldMapFont::ALPHABET_SIZE; i++) {
                this->preRenderGlyph(font, boldMetrics, jvm::charAt(WorldMapFont::ALPHABET, i), i, true);
            }
        }
    }
    jvm::JArray<jbyte> trimmedData = jvm::JArray<jbyte>(this->dataIndex);
    for (jint j = 0; j < this->dataIndex; j++) {
        trimmedData[j] = this->data[j];
    }
    this->data = trimmedData;
}

WorldMapFont::~WorldMapFont() {
}

// client!fd.a (Lclient!na;IIIZ)V
void WorldMapFont::renderString(jvm::Ref<JagString> s, jint x, jint y, jint color, jboolean shadow) {
    if (this->grayscale || (color == 0)) {
        shadow = false;
    }
    for (jint i = 0; i < s->length(); i++) {
        jint index = WorldMapFont::CHAR_INDEXES[s->charAt(i)];
        if (shadow) {
            this->renderGlyph(index, x + 1, y, 1, this->data);
            this->renderGlyph(index, x, y + 1, 1, this->data);
        }
        this->renderGlyph(index, x, y, color, this->data);
        x += this->data[index + 7];
    }
}

// client!fd.a ()I
jint WorldMapFont::getLineHeight() {
    return this->data[8] - 1;
}

// client!fd.a ([I[BIIIIIII)V
void WorldMapFont::renderGlyphGrayscale(jvm::JArray<jint> dest, jvm::JArray<jbyte> src, jint color, jint srcIndex, jint destIndex, jint w, jint h, jint destStride, jint srcStride) {
    for (jint y = -h; y < 0; y++) {
        for (jint x = -w; x < 0; x++) {
            jint intensity = src[srcIndex++] & 0xFF;
            if (intensity <= 30) {
                destIndex++;
            } else if (intensity >= 230) {
                dest[destIndex++] = color;
            } else {
                jint backgroundColor = dest[destIndex];
                dest[destIndex++] = ((((color & 0xFF00FF) * intensity + (backgroundColor & 0xFF00FF) * (256 - intensity)) & -16711936) + (((color & 0xFF00) * intensity + (backgroundColor & 0xFF00) * (256 - intensity)) & 0xFF0000)) >> 8;
            }
        }
        destIndex += destStride;
        srcIndex += srcStride;
    }
}

// client!fd.a (IIII[B)V
void WorldMapFont::renderGlyph(jint index, jint x, jint y, jint color, jvm::JArray<jbyte> src) {
    jint drawX = x + src[index + 5];
    jint drawY = y - src[index + 6];
    jint width = (jint)src[index + 3];
    jint height = (jint)src[index + 4];
    jint srcIndex = src[index] * 16384 + src[index + 1] * 128 + src[index + 2];
    jint destIndex = drawX + drawY * SoftwareRaster::width;
    jint destStride = SoftwareRaster::width - width;
    jint srcStride = 0;
    jint clip = 0;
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
    if (this->grayscale) {
        this->renderGlyphGrayscale(SoftwareRaster::pixels, src, color, srcIndex, destIndex, width, height, destStride, srcStride);
    } else {
        this->renderGlyphMono(SoftwareRaster::pixels, src, color, srcIndex, destIndex, width, height, destStride, srcStride);
    }
}

// client!fd.b ([I[BIIIIIII)V
void WorldMapFont::renderGlyphMono(jvm::JArray<jint> dest, jvm::JArray<jbyte> src, jint color, jint srcIndex, jint destIndex, jint w, jint h, jint destStride, jint srcStride) {
    jint widthQuads = -(w >> 2);
    jint widthRemainder = -(w & 0x3);
    for (jint y = -h; y < 0; y++) {
        jint q = 0;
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

// client!fd.b (Lclient!na;IIIZ)V
void WorldMapFont::renderStringCenter(jvm::Ref<JagString> text, jint x, jint y, jint color) {
    jint halfWidth = this->getStringWidth(text) / 2;
    jint ascent = this->getAscent();
    if (x - halfWidth <= SoftwareRaster::clipRight && (x + halfWidth >= SoftwareRaster::clipLeft && (y - ascent <= SoftwareRaster::clipBottom && y >= 0))) {
        this->renderString(text, x - halfWidth, y, color, true);
    }
}

// client!fd.a (Ljava/awt/Font;Ljava/awt/FontMetrics;CIZ)V
void WorldMapFont::preRenderGlyph(jvm::Ref<jext::java_awt_Font> font, jvm::Ref<jext::java_awt_FontMetrics> metrics, jchar ch, jint glyphIndex, jboolean doubleRender) {
    RT4_NOT_PORTED("WorldMapFont.preRenderGlyph(Font, FontMetrics, char, int, boolean)");
    /* Java:
    {
        int charWidth = metrics.charWidth(ch);
        int advanceWidth = charWidth;
        if (doubleRender) {
            try {
                if (ch == '/') {
                    doubleRender = false;
                }
                if (ch == 'f' || ch == 't' || ch == 'w' || ch == 'v' || ch == 'k' || ch == 'x' || ch == 'y' || ch == 'A' || ch == 'V' || ch == 'W') {
                    charWidth++;
                }
            } catch (Exception ignored) {
            }
        }
        int maxAscent = metrics.getMaxAscent();
        int totalHeight = metrics.getMaxAscent() + metrics.getMaxDescent();
        int lineHeight = metrics.getHeight();
        Image img = GameShell.canvas.createImage(charWidth, totalHeight);
        Graphics g = img.getGraphics();
        g.setColor(Color.black);
        g.fillRect(0, 0, charWidth, totalHeight);
        g.setColor(Color.white);
        g.setFont(font);
        g.drawString(ch + "", 0, maxAscent);
        if (doubleRender) {
            g.drawString(ch + "", 1, maxAscent);
        }
        int[] pixels = new int[charWidth * totalHeight];
        PixelGrabber grabber = new PixelGrabber(img, 0, 0, charWidth, totalHeight, pixels, 0, charWidth);
        try {
            grabber.grabPixels();
        } catch (Exception ignored) {
        }
        img.flush();
        int minX = 0;
        int minY = 0;
        int maxX = charWidth;
        int maxY = totalHeight;
        int row;
        int col;
        int pixel;
        findMinY:
        for (row = 0; row < totalHeight; row++) {
            for (col = 0; col < charWidth; col++) {
                pixel = pixels[col + row * charWidth];
                if ((pixel & 0xFFFFFF) != 0) {
                    minY = row;
                    break findMinY;
                }
            }
        }
        findMinX:
        for (row = 0; row < charWidth; row++) {
            for (col = 0; col < totalHeight; col++) {
                pixel = pixels[row + col * charWidth];
                if ((pixel & 0xFFFFFF) != 0) {
                    minX = row;
                    break findMinX;
                }
            }
        }
        findMaxY:
        for (row = totalHeight - 1; row >= 0; row--) {
            for (col = 0; col < charWidth; col++) {
                pixel = pixels[col + row * charWidth];
                if ((pixel & 0xFFFFFF) != 0) {
                    maxY = row + 1;
                    break findMaxY;
                }
            }
        }
        findMaxX:
        for (row = charWidth - 1; row >= 0; row--) {
            for (col = 0; col < totalHeight; col++) {
                pixel = pixels[row + col * charWidth];
                if ((pixel & 0xFFFFFF) != 0) {
                    maxX = row + 1;
                    break findMaxX;
                }
            }
        }
        this.data[glyphIndex * 9] = (byte) (this.dataIndex / 16384);
        this.data[glyphIndex * 9 + 1] = (byte) (this.dataIndex / 128 & 0x7F);
        this.data[glyphIndex * 9 + 2] = (byte) (this.dataIndex & 0x7F);
        this.data[glyphIndex * 9 + 3] = (byte) (maxX - minX);
        this.data[glyphIndex * 9 + 4] = (byte) (maxY - minY);
        this.data[glyphIndex * 9 + 5] = (byte) minX;
        this.data[glyphIndex * 9 + 6] = (byte) (maxAscent - minY);
        this.data[glyphIndex * 9 + 7] = (byte) advanceWidth;
        this.data[glyphIndex * 9 + 8] = (byte) lineHeight;
        for (row = minY; row < maxY; row++) {
            for (col = minX; col < maxX; col++) {
                pixel = pixels[col + row * charWidth] & 0xFF;
                if (pixel > 30 && pixel < 230) {
                    this.grayscale = true;
                }
                this.data[this.dataIndex++] = (byte) pixel;
            }
        }
    }
    */
}

// client!fd.a (Lclient!na;)I
jint WorldMapFont::getStringWidth(jvm::Ref<JagString> text) {
    jint width = 0;
    for (jint i = 0; i < text->length(); i++) {
        if (text->charAt(i) == 64 && i + 4 < text->length() && text->charAt(i + 4) == 64) {
            i += 4;
        } else if (text->charAt(i) == 126 && i + 4 < text->length() && text->charAt(i + 4) == 126) {
            i += 4;
        } else {
            width += this->data[WorldMapFont::CHAR_INDEXES[text->charAt(i)] + 7];
        }
    }
    return width;
}

// client!fd.c ()I
jint WorldMapFont::getAscent() {
    return (jint)this->data[6];
}

// static initializers, in Java's textual order
void WorldMapFont::clinit() {
    ALPHABET_SIZE = jvm::length(WorldMapFont::ALPHABET);
    CHAR_INDEXES = jvm::JArray<jint>(256);
    {
        for (jint i = 0; i < 256; i++) {
            jint charIndex = jvm::indexOfChar(WorldMapFont::ALPHABET, i);
            if (charIndex == -1) {
                charIndex = 74;
            }
            WorldMapFont::CHAR_INDEXES[i] = charIndex * 9;
        }
    }
}


} // namespace rt4
