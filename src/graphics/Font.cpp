#include "graphics/Font.h"

#include <cmath>

#include "cache/Js5.h"
#include "core/Text.h"
#include "core/SecondaryNode.h"
#include "graphics/GlFont.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SpriteLoader.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Text Font::buffer;
JArray<Text> Font::lines;
int Font::strikethroughColor = -1;
int Font::underlineColor = -1;
int Font::extraSpaceWidth = 0;
int Font::color = 0;
int Font::alphaOverride = 256;
int Font::alpha = 256;
int Font::shadowColor = -1;
int Font::shadowColorOverride = -1;
int Font::colorOverride = 0;
int Font::spaceWidth = 0;

Font::Font(JArray<int8_t> data, JArray<int> xOffsets, JArray<int> yOffsets, JArray<int> innerWidths, JArray<int> innerHeights) {
    spriteXOffsets = xOffsets;
    spriteYOffsets = yOffsets;
    spriteInnerWidths = innerWidths;
    spriteInnerHeights = innerHeights;
    decode(data);
    int minTop = 2147483647;
    int maxBottom = INT32_MIN;
    for (int i = 0; i < 256; i++) {
        if (spriteYOffsets[i] < minTop && spriteInnerHeights[i] != 0) {
            minTop = spriteYOffsets[i];
        }
        if (spriteYOffsets[i] + spriteInnerHeights[i] > maxBottom) {
            maxBottom = spriteYOffsets[i] + spriteInnerHeights[i];
        }
    }
    paragraphTopPadding = lineHeight - minTop;
    paragraphBottomPadding = maxBottom - lineHeight;
}

Font::Font(JArray<int8_t> data) {
    decode(data);
}

Font::~Font() {
}

Text Font::escape(Text str) {
    int len = str.length();
    int extra = 0;
    int i = 0;
    for (int j = 0; j < len; j++) {
        i = str.charAt(j);
        if ((i == 60) || (i == 62)) {
            extra += 3;
        }
    }
    Text result = "";
    for (i = 0; i < len; i++) {
        int ch = str.charAt(i);
        if (ch == 60) {
            result += "<lt>";
        } else if (ch == 62) {
            result += "<gt>";
        } else {
            result.append(ch);
        }
    }
    return result;
}

int Font::calculateKerning(JArray<JArray<int8_t>> leftGlyphs, JArray<JArray<int8_t>> rightGlyphs, JArray<int> offsets, JArray<int> widths, JArray<int> heights, int leftIdx, int rightIdx) {
    int leftTop = offsets[leftIdx];
    int leftBottom = leftTop + heights[leftIdx];
    int rightTop = offsets[rightIdx];
    int rightBottom = rightTop + heights[rightIdx];
    int top = leftTop;
    if (rightTop > leftTop) {
        top = rightTop;
    }
    int bottom = leftBottom;
    if (rightBottom < leftBottom) {
        bottom = rightBottom;
    }
    int minKern = widths[leftIdx];
    if (widths[rightIdx] < minKern) {
        minKern = widths[rightIdx];
    }
    JArray<int8_t> leftRow = rightGlyphs[leftIdx];
    JArray<int8_t> rightRow = leftGlyphs[rightIdx];
    int leftOff = top - leftTop;
    int rightOff = top - rightTop;
    for (int y = top; y < bottom; y++) {
        int kern = [&]() -> int { int8_t seq1 = leftRow[leftOff++]; return seq1 + rightRow[rightOff++]; }();
        if (kern < minKern) {
            minKern = kern;
        }
    }
    return -minKern;
}

Ref<Font> Font::createFont(JArray<int8_t> data) {
    if (data == nullptr) {
        return nullptr;
    }
    Ref<Font> font;
    if (GlRenderer::enabled) {
        font = jnew<GlFont>(data, SpriteLoader::xOffsets, SpriteLoader::yOffsets, SpriteLoader::innerWidths, SpriteLoader::innerHeights, SpriteLoader::pixels);
    } else {
        font = jnew<SoftwareFont>(data, SpriteLoader::xOffsets, SpriteLoader::yOffsets, SpriteLoader::innerWidths, SpriteLoader::innerHeights, SpriteLoader::pixels);
    }
    SpriteLoader::clear();
    return font;
}

Ref<Font> Font::load(int fontId, Ref<Js5> spriteJs5, Ref<Js5> fontJs5) {
    return SpriteLoader::decode(spriteJs5, 0, fontId) ? createFont(fontJs5->fetchFile(fontId, 0)) : Ref<Font>();
}

int Font::drawInterfaceText(Text text, int x, int y, int w, int h, int color, int shadow, int alpha, int valign, int halign) {
    return renderParagraphAlpha(text, x, y, w, h, color, shadow, alpha, valign, halign);
}

void Font::render(Text text, int x, int y) {
    int baseY = y - lineHeight;
    int tagStart = -1;
    int prevChar = 0;
    int len = text.length();
    for (int i = 0; i < len; i++) {
        int ch = text.charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            int iconIdx = 0;
            if (ch == 62 && tagStart != -1) {
                Text tag = text.substring(tagStart + 1, i);
                tagStart = -1;
                if (tag == "lt") {
                    ch = 60;
                } else if (tag == "gt") {
                    ch = 62;
                } else if (tag == "nbsp") {
                    ch = 160;
                } else if (tag == "shy") {
                    ch = 173;
                } else if (tag == "times") {
                    ch = 215;
                } else if (tag == "euro") {
                    ch = 128;
                } else if (tag == "copy") {
                    ch = 169;
                } else {
                    if (tag != "reg") {
                        if (tag.startsWith("img=")) {
                            try {
                                iconIdx = tag.substring(4).toNumber();
                                Ref<IndexedSprite> icon = nameIcons[iconIdx];
                                int iconHeight = nameIconHeights == nullptr ? icon->innerHeight : nameIconHeights[iconIdx];
                                if (alphaOverride == 256) {
                                    icon->renderTransparent(x, baseY + lineHeight - iconHeight);
                                } else {
                                    icon->renderAlpha(x, baseY + lineHeight - iconHeight, alphaOverride);
                                }
                                x += icon->innerWidth;
                                prevChar = 0;
                            } catch (const jvm::Exception&) {
                            }
                        } else {
                            parseTag(tag);
                        }
                        continue;
                    }
                    ch = 174;
                }
            }
            if (tagStart == -1) {
                if (kerning != nullptr && prevChar != 0) {
                    x += kerning[(prevChar << 8) + ch];
                }
                int glyphW = spriteInnerWidths[ch];
                iconIdx = spriteInnerHeights[ch];
                if (ch == 32) {
                    if (spaceWidth > 0) {
                        extraSpaceWidth += spaceWidth;
                        x += extraSpaceWidth >> 8;
                        extraSpaceWidth &= 0xFF;
                    }
                } else if (alphaOverride == 256) {
                    if (shadowColorOverride != -1) {
                        renderGlyph(ch, x + spriteXOffsets[ch] + 1, baseY + spriteYOffsets[ch] + 1, glyphW, iconIdx, shadowColorOverride);
                    }
                    renderGlyph(ch, x + spriteXOffsets[ch], baseY + spriteYOffsets[ch], glyphW, iconIdx, colorOverride);
                } else {
                    if (shadowColorOverride != -1) {
                        renderGlyphTransparent(ch, x + spriteXOffsets[ch] + 1, baseY + spriteYOffsets[ch] + 1, glyphW, iconIdx, shadowColorOverride, alphaOverride);
                    }
                    renderGlyphTransparent(ch, x + spriteXOffsets[ch], baseY + spriteYOffsets[ch], glyphW, iconIdx, colorOverride, alphaOverride);
                }
                int advanceW = glyphWidths[ch];
                if (strikethroughColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + jvm::d2i(((double)lineHeight * 0.7)), advanceW, strikethroughColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + jvm::d2i(((double)lineHeight * 0.7)), advanceW, strikethroughColor);
                    }
                }
                if (underlineColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + lineHeight + 1, advanceW, underlineColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + lineHeight + 1, advanceW, underlineColor);
                    }
                }
                x += advanceW;
                prevChar = ch;
            }
        }
    }
}

int Font::getMaxLineWidth(Text text, int maxWidth) {
    int lineCount = splitParagraph(text, JArray<int>{maxWidth}, lines);
    int maxW = 0;
    for (int i = 0; i < lineCount; i++) {
        int w = getStringWidth(lines[i]);
        if (w > maxW) {
            maxW = w;
        }
    }
    return maxW;
}

void Font::renderLeft(Text text, int x, int y, int color, int shadow) {
    if (text != nullptr) {
        setColors(color, shadow);
        render(text, x, y);
    }
}

int Font::getStringWidth(Text text) {
    if (text == nullptr) {
        return 0;
    }
    int tagStart = -1;
    int prevChar = 0;
    int totalWidth = 0;
    int len = text.length();
    for (int i = 0; i < len; i++) {
        int ch = text.charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            if (ch == 62 && tagStart != -1) {
                Text tag = text.substring(tagStart + 1, i);
                tagStart = -1;
                if (tag == "lt") {
                    ch = 60;
                } else if (tag == "gt") {
                    ch = 62;
                } else if (tag == "nbsp") {
                    ch = 160;
                } else if (tag == "shy") {
                    ch = 173;
                } else if (tag == "times") {
                    ch = 215;
                } else if (tag == "euro") {
                    ch = 128;
                } else if (tag == "copy") {
                    ch = 169;
                } else {
                    if (tag != "reg") {
                        if (tag.startsWith("img=")) {
                            try {
                                int iconIdx = tag.substring(4).toNumber();
                                totalWidth += nameIcons[iconIdx]->innerWidth;
                                prevChar = 0;
                            } catch (const jvm::Exception&) {
                            }
                        }
                        continue;
                    }
                    ch = 174;
                }
            }
            if (tagStart == -1) {
                totalWidth += glyphWidths[ch];
                if (kerning != nullptr && prevChar != 0) {
                    totalWidth += kerning[(prevChar << 8) + ch];
                }
                prevChar = ch;
            }
        }
    }
    return totalWidth;
}

int Font::renderWavyText(Text text, int x, int y, Ref<jvm::JRandom> random_, int seed) {
    if (text == nullptr) {
        return 0;
    }
    random_->setSeed((int64_t)seed);
    setColors(16777215, 0, (random_->nextInt() & 0x1F) + 192);
    int len = text.length();
    JArray<int> yOffsets = JArray<int>(len);
    int maxOffset = 0;
    for (int i = 0; i < len; i++) {
        yOffsets[i] = maxOffset;
        if ((random_->nextInt() & 0x3) == 0) {
            maxOffset++;
        }
    }
    renderOffset(text, x, y, yOffsets, nullptr);
    return maxOffset;
}

int Font::getParagraphLineCount(Text text, int width) {
    return splitParagraph(text, JArray<int>{width}, lines);
}

void Font::parseTag(Text tag) {
    try {
        if (tag.startsWith("col=")) {
            colorOverride = tag.substring(4).toNumber(16);
        } else if (tag == "/col") {
            colorOverride = color;
        } else if (tag.startsWith("trans=")) {
            alphaOverride = tag.substring(6).toNumber();
        } else if (tag == "/trans") {
            alphaOverride = alpha;
        } else if (tag.startsWith("str=")) {
            strikethroughColor = tag.substring(4).toNumber(16);
        } else if (tag == "str") {
            strikethroughColor = 0x800000;
        } else if (tag == "/str") {
            strikethroughColor = -1;
        } else if (tag.startsWith("u=")) {
            underlineColor = tag.substring(2).toNumber(16);
        } else if (tag == "u") {
            underlineColor = 0;
        } else if (tag == "/u") {
            underlineColor = -1;
        } else if (tag.startsWith("shad=")) {
            shadowColorOverride = tag.substring(5).toNumber(16);
        } else if (tag == "shad") {
            shadowColorOverride = 0;
        } else if (tag == "/shad") {
            shadowColorOverride = shadowColor;
        } else if (tag == "br") {
            setColors(color, shadowColor, alpha);
        }
    } catch (const jvm::Exception&) {
    }
}

int Font::getGlyphWidth(int ch) {
    return glyphWidths[ch & 0xFF];
}

void Font::renderRight(Text string, int x, int y, int color, int shadow) {
    if (string != nullptr) {
        setColors(color, shadow);
        render(string, x - getStringWidth(string), y);
    }
}

void Font::justify(Text text, int lineWidth) {
    int spaceCount = 0;
    bool inTag = false;
    int len = text.length();
    for (int i = 0; i < len; i++) {
        int ch = text.charAt(i);
        if (ch == 60) {
            inTag = true;
        } else if (ch == 62) {
            inTag = false;
        } else if (!inTag && ch == 32) {
            spaceCount++;
        }
    }
    if (spaceCount > 0) {
        spaceWidth = jvm::idiv(((lineWidth - getStringWidth(text)) << 8), spaceCount);
    }
}

int Font::splitParagraph(Text text, JArray<int> widths, JArray<Text> result) {
    if (text == nullptr) {
        return 0;
    }
    buffer = "";
    int lineWidth = 0;
    int lineStart = 0;
    int breakPos = -1;
    int breakWidth = 0;
    int8_t breakTrim = (int8_t)0;
    int tagStart = -1;
    int prevChar = 0;
    int lineIdx = 0;
    int len = text.length();
    for (int i = 0; i < len; i++) {
        int ch = text.charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            if (ch == 62 && tagStart != -1) {
                Text tag = text.substring(tagStart + 1, i);
                tagStart = -1;
                buffer.append(60);
                buffer += tag;
                buffer.append(62);
                if (tag == "br") {
                    result[lineIdx] = buffer.substring(lineStart, buffer.length());
                    lineIdx++;
                    lineStart = buffer.length();
                    lineWidth = 0;
                    breakPos = -1;
                    prevChar = 0;
                } else if (tag == "lt") {
                    lineWidth += getGlyphWidth(60);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 60];
                    }
                    prevChar = 60;
                } else if (tag == "gt") {
                    lineWidth += getGlyphWidth(62);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 62];
                    }
                    prevChar = 62;
                } else if (tag == "nbsp") {
                    lineWidth += getGlyphWidth(160);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 160];
                    }
                    prevChar = 160;
                } else if (tag == "shy") {
                    lineWidth += getGlyphWidth(173);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 173];
                    }
                    prevChar = 173;
                } else if (tag == "times") {
                    lineWidth += getGlyphWidth(215);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 215];
                    }
                    prevChar = 215;
                } else if (tag == "euro") {
                    lineWidth += getGlyphWidth(128);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 128];
                    }
                    prevChar = 128;
                } else if (tag == "copy") {
                    lineWidth += getGlyphWidth(169);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 169];
                    }
                    prevChar = 169;
                } else if (tag == "reg") {
                    lineWidth += getGlyphWidth(174);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 174];
                    }
                    prevChar = 174;
                } else if (tag.startsWith("img=")) {
                    try {
                        int iconIdx = tag.substring(4).toNumber();
                        lineWidth += nameIcons[iconIdx]->innerWidth;
                        prevChar = 0;
                    } catch (const jvm::Exception&) {
                    }
                }
                ch = 0;
            }
            if (tagStart == -1) {
                if (ch != 0) {
                    buffer.append(ch);
                    lineWidth += glyphWidths[ch];
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + ch];
                    }
                    prevChar = ch;
                }
                if (ch == 32) {
                    breakPos = buffer.length();
                    breakWidth = lineWidth;
                    breakTrim = (int8_t)1;
                }
                if (widths != nullptr && lineWidth > widths[lineIdx < widths.length() ? lineIdx : widths.length() - 1] && breakPos >= 0) {
                    result[lineIdx] = buffer.substring(lineStart, breakPos - breakTrim);
                    lineIdx++;
                    lineStart = breakPos;
                    breakPos = -1;
                    lineWidth -= breakWidth;
                    prevChar = 0;
                }
                if (ch == 45) {
                    breakPos = buffer.length();
                    breakWidth = lineWidth;
                    breakTrim = (int8_t)0;
                }
            }
        }
    }
    if (buffer.length() > lineStart) {
        result[lineIdx] = buffer.substring(lineStart, buffer.length());
        lineIdx++;
    }
    return lineIdx;
}

void Font::renderShake(Text text, int x, int y, int color, int tick, int amplitude) {
    if (text == nullptr) {
        return;
    }
    setColors(color, 0);
    double wave = 7.0 - (double)amplitude / 8.0;
    if (wave < 0.0) {
        wave = 0.0;
    }
    int len = text.length();
    JArray<int> yOffsets = JArray<int>(len);
    for (int i = 0; i < len; i++) {
        yOffsets[i] = jvm::d2i((std::sin((double)i / 1.5 + (double)tick / 1.0) * wave));
    }
    renderOffset(text, x - getStringWidth(text) / 2, y, nullptr, yOffsets);
}

int Font::renderParagraphAlpha(Text text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, int lineSpacing) {
    if (text == nullptr) {
        return 0;
    }
    setColors(color, shadow, 256);
    if (lineSpacing == 0) {
        lineSpacing = lineHeight;
    }
    JArray<int> lineWidths = JArray<int>{w};
    if (h < paragraphTopPadding + paragraphBottomPadding + lineSpacing && h < lineSpacing + lineSpacing) {
        lineWidths = nullptr;
    }
    int lineCount = splitParagraph(text, lineWidths, lines);
    if (valign == 3 && lineCount == 1) {
        valign = 1;
    }
    int curY = 0;
    int i = 0;
    if (valign == 0) {
        curY = y + paragraphTopPadding;
    } else if (valign == 1) {
        curY = y + paragraphTopPadding + (h - paragraphTopPadding - paragraphBottomPadding - (lineCount - 1) * lineSpacing) / 2;
    } else if (valign == 2) {
        curY = y + h - paragraphBottomPadding - (lineCount - 1) * lineSpacing;
    } else {
        i = jvm::idiv((h - paragraphTopPadding - paragraphBottomPadding - (lineCount - 1) * lineSpacing), (lineCount + 1));
        if (i < 0) {
            i = 0;
        }
        curY = y + paragraphTopPadding + i;
        lineSpacing += i;
    }
    for (i = 0; i < lineCount; i++) {
        if (halign == 0) {
            render(lines[i], x, curY);
        } else if (halign == 1) {
            render(lines[i], x + (w - getStringWidth(lines[i])) / 2, curY);
        } else if (halign == 2) {
            render(lines[i], x + w - getStringWidth(lines[i]), curY);
        } else if (i == lineCount - 1) {
            render(lines[i], x, curY);
        } else {
            justify(lines[i], w);
            render(lines[i], x, curY);
            spaceWidth = 0;
        }
        curY += lineSpacing;
    }
    return lineCount;
}

void Font::renderWave2(Text text, int x, int y, int color, int tick) {
    if (text == nullptr) {
        return;
    }
    setColors(color, 0);
    int len = text.length();
    JArray<int> xOffsets = JArray<int>(len);
    JArray<int> yOffsets = JArray<int>(len);
    for (int i = 0; i < len; i++) {
        xOffsets[i] = jvm::d2i((std::sin((double)i / 5.0 + (double)tick / 5.0) * 5.0));
        yOffsets[i] = jvm::d2i((std::sin((double)i / 3.0 + (double)tick / 5.0) * 5.0));
    }
    renderOffset(text, x - getStringWidth(text) / 2, y, xOffsets, yOffsets);
}

void Font::renderWave(Text text, int x, int y, int color, int tick) {
    if (text == nullptr) {
        return;
    }
    setColors(color, 0);
    int len = text.length();
    JArray<int> yOffsets = JArray<int>(len);
    for (int i = 0; i < len; i++) {
        yOffsets[i] = jvm::d2i((std::sin((double)i / 2.0 + (double)tick / 5.0) * 5.0));
    }
    renderOffset(text, x - getStringWidth(text) / 2, y, nullptr, yOffsets);
}

void Font::setNameIcons(JArray<Ref<IndexedSprite>> icons, JArray<int> heights) {
    if (heights != nullptr && heights.length() != icons.length()) {
        throw jvm::IllegalArgumentException();
    }
    nameIcons = icons;
    nameIconHeights = heights;
}

void Font::setColors(int rgb, int shadow) {
    strikethroughColor = -1;
    underlineColor = -1;
    shadowColor = shadow;
    shadowColorOverride = shadow;
    color = rgb;
    colorOverride = rgb;
    alpha = 256;
    alphaOverride = 256;
    spaceWidth = 0;
    extraSpaceWidth = 0;
}

void Font::renderCenter(Text text, int x, int y, int color, int shadow) {
    if (text != nullptr) {
        setColors(color, shadow);
        render(text, x - getStringWidth(text) / 2, y);
    }
}

void Font::decode(JArray<int8_t> data) {
    glyphWidths = JArray<int>(256);
    int pos = 0;
    if (data.length() == 257) {
        for (pos = 0; pos < glyphWidths.length(); pos++) {
            glyphWidths[pos] = data[pos] & 0xFF;
        }
        lineHeight = data[256] & 0xFF;
        return;
    }
    pos = 0;
    for (int i = 0; i < 256; i++) {
        glyphWidths[i] = data[pos++] & 0xFF;
    }
    JArray<int> glyphHeights = JArray<int>(256);
    JArray<int> glyphWidthArr = JArray<int>(256);
    int i = 0;
    for (i = 0; i < 256; i++) {
        glyphHeights[i] = data[pos++] & 0xFF;
    }
    for (i = 0; i < 256; i++) {
        glyphWidthArr[i] = data[pos++] & 0xFF;
    }
    JArray<JArray<int8_t>> rightGlyphs = JArray<JArray<int8_t>>(256);
    int k = 0;
    for (int j = 0; j < 256; j++) {
        rightGlyphs[j] = JArray<int8_t>(glyphHeights[j]);
        int8_t acc = (int8_t)0;
        for (k = 0; k < rightGlyphs[j].length(); k++) {
            acc += data[pos++];
            rightGlyphs[j][k] = acc;
        }
    }
    JArray<JArray<int8_t>> leftGlyphs = JArray<JArray<int8_t>>(256);
    int m = 0;
    for (m = 0; m < 256; m++) {
        leftGlyphs[m] = JArray<int8_t>(glyphHeights[m]);
        int8_t acc = (int8_t)0;
        for (int n = 0; n < leftGlyphs[m].length(); n++) {
            acc += data[pos++];
            leftGlyphs[m][n] = acc;
        }
    }
    kerning = JArray<int8_t>(65536);
    for (m = 0; m < 256; m++) {
        if (m != 32 && m != 160) {
            for (k = 0; k < 256; k++) {
                if (k != 32 && k != 160) {
                    kerning[(m << 8) + k] = (int8_t)calculateKerning(rightGlyphs, leftGlyphs, glyphWidthArr, glyphWidths, glyphHeights, m, k);
                }
            }
        }
    }
    lineHeight = glyphWidthArr[32] + glyphHeights[32];
}

void Font::setColors(int rgb, int shadow, int a) {
    strikethroughColor = -1;
    underlineColor = -1;
    shadowColor = shadow;
    shadowColorOverride = shadow;
    color = rgb;
    colorOverride = rgb;
    alpha = a;
    alphaOverride = a;
    spaceWidth = 0;
    extraSpaceWidth = 0;
}

int Font::renderWavyTextAligned(Text text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, Ref<jvm::JRandom> random_, int seed, JArray<int> bounds) {
    if (text == nullptr) {
        return 0;
    }
    random_->setSeed((int64_t)seed);
    setColors(color, shadow, (random_->nextInt() & 0x1F) + 192);
    int len = text.length();
    JArray<int> xOffsets = JArray<int>(len);
    int maxOffset = 0;
    int i = 0;
    for (i = 0; i < len; i++) {
        xOffsets[i] = maxOffset;
        if ((random_->nextInt() & 0x3) == 0) {
            maxOffset++;
        }
    }
    i = x;
    int curY = y + paragraphTopPadding;
    int totalW = -1;
    if (valign == 1) {
        curY += (h - paragraphTopPadding - paragraphBottomPadding) / 2;
    } else if (valign == 2) {
        curY = y + h - paragraphBottomPadding;
    }
    if (halign == 1) {
        totalW = getStringWidth(text) + maxOffset;
        i = x + (w - totalW) / 2;
    } else if (halign == 2) {
        totalW = getStringWidth(text) + maxOffset;
        i = x + w - totalW;
    }
    renderOffset(text, i, curY, xOffsets, nullptr);
    if (bounds != nullptr) {
        if (totalW == -1) {
            totalW = getStringWidth(text) + maxOffset;
        }
        bounds[0] = i;
        bounds[1] = curY - paragraphTopPadding;
        bounds[2] = totalW;
        bounds[3] = paragraphTopPadding + paragraphBottomPadding;
    }
    return maxOffset;
}

void Font::renderOffset(Text text, int x, int y, JArray<int> xOffsets, JArray<int> yOffsets) {
    int baseY = y - lineHeight;
    int tagStart = -1;
    int prevChar = 0;
    int charIdx = 0;
    int len = text.length();
    for (int i = 0; i < len; i++) {
        int ch = text.charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            int xOff = 0;
            int yOff = 0;
            int iconIdx = 0;
            if (ch == 62 && tagStart != -1) {
                Text tag = text.substring(tagStart + 1, i);
                tagStart = -1;
                if (tag == "lt") {
                    ch = 60;
                } else if (tag == "gt") {
                    ch = 62;
                } else if (tag == "nbsp") {
                    ch = 160;
                } else if (tag == "shy") {
                    ch = 173;
                } else if (tag == "times") {
                    ch = 215;
                } else if (tag == "euro") {
                    ch = 128;
                } else if (tag == "copy") {
                    ch = 169;
                } else {
                    if (tag != "reg") {
                        if (tag.startsWith("img=")) {
                            try {
                                if (xOffsets == nullptr) {
                                    xOff = 0;
                                } else {
                                    xOff = xOffsets[charIdx];
                                }
                                if (yOffsets == nullptr) {
                                    yOff = 0;
                                } else {
                                    yOff = yOffsets[charIdx];
                                }
                                charIdx++;
                                iconIdx = tag.substring(4).toNumber();
                                Ref<IndexedSprite> icon = nameIcons[iconIdx];
                                int iconHeight = nameIconHeights == nullptr ? icon->innerHeight : nameIconHeights[iconIdx];
                                if (alphaOverride == 256) {
                                    icon->renderTransparent(x + xOff, baseY + lineHeight - iconHeight + yOff);
                                } else {
                                    icon->renderAlpha(x + xOff, baseY + lineHeight - iconHeight + yOff, alphaOverride);
                                }
                                x += icon->innerWidth;
                                prevChar = 0;
                            } catch (const jvm::Exception&) {
                            }
                        } else {
                            parseTag(tag);
                        }
                        continue;
                    }
                    ch = 174;
                }
            }
            if (tagStart == -1) {
                if (kerning != nullptr && prevChar != 0) {
                    x += kerning[(prevChar << 8) + ch];
                }
                int glyphW = spriteInnerWidths[ch];
                xOff = spriteInnerHeights[ch];
                if (xOffsets == nullptr) {
                    yOff = 0;
                } else {
                    yOff = xOffsets[charIdx];
                }
                if (yOffsets == nullptr) {
                    iconIdx = 0;
                } else {
                    iconIdx = yOffsets[charIdx];
                }
                charIdx++;
                if (ch == 32) {
                    if (spaceWidth > 0) {
                        extraSpaceWidth += spaceWidth;
                        x += extraSpaceWidth >> 8;
                        extraSpaceWidth &= 0xFF;
                    }
                } else if (alphaOverride == 256) {
                    if (shadowColorOverride != -1) {
                        renderGlyph(ch, x + spriteXOffsets[ch] + yOff + 1, baseY + spriteYOffsets[ch] + 1 + iconIdx, glyphW, xOff, shadowColorOverride);
                    }
                    renderGlyph(ch, x + spriteXOffsets[ch] + yOff, baseY + spriteYOffsets[ch] + iconIdx, glyphW, xOff, colorOverride);
                } else {
                    if (shadowColorOverride != -1) {
                        renderGlyphTransparent(ch, x + spriteXOffsets[ch] + yOff + 1, baseY + spriteYOffsets[ch] + 1 + iconIdx, glyphW, xOff, shadowColorOverride, alphaOverride);
                    }
                    renderGlyphTransparent(ch, x + spriteXOffsets[ch] + yOff, baseY + spriteYOffsets[ch] + iconIdx, glyphW, xOff, colorOverride, alphaOverride);
                }
                int advanceW = glyphWidths[ch];
                if (strikethroughColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + jvm::d2i(((double)lineHeight * 0.7)), advanceW, strikethroughColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + jvm::d2i(((double)lineHeight * 0.7)), advanceW, strikethroughColor);
                    }
                }
                if (underlineColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + lineHeight, advanceW, underlineColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + lineHeight, advanceW, underlineColor);
                    }
                }
                x += advanceW;
                prevChar = ch;
            }
        }
    }
}

void Font::clinit() {
    buffer = "";
    lines = JArray<Text>(100);
}

} // namespace rt4
