#include "rt4/Font.h"

#include <cmath>

#include "rt4/GlFont.h"
#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/SecondaryNode.h"
#include "rt4/SoftwareFont.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<JagString> Font::TAG_GT;
jvm::Ref<JagString> Font::TAG_LT;
jvm::Ref<JagString> Font::TAG_SHAD1;
jvm::Ref<JagString> Font::TAB_SHY;
jvm::Ref<JagString> Font::TAG_TRANS1;
jvm::Ref<JagString> Font::TAG_U1;
jvm::Ref<JagString> Font::TAG_STR1;
jvm::Ref<JagString> Font::TAB_EURO;
jvm::Ref<JagString> Font::TAG_COL2;
jvm::Ref<JagString> Font::TAG_SHAD3;
jvm::Ref<JagString> Font::TAG_COL1;
jvm::Ref<JagString> Font::TAG_U2;
jvm::Ref<JagString> Font::TAB_TIMES;
jvm::Ref<JagString> Font::TAG_TRANS2;
jvm::Ref<JagString> Font::TAG_NBSP;
jvm::Ref<JagString> Font::TAG_U3;
jvm::Ref<JagString> Font::TAG_BR;
jvm::Ref<JagString> Font::TAG_SHAD2;
jvm::Ref<JagString> Font::TAG_IMG;
jvm::Ref<JagString> Font::TAB_COPY;
jvm::Ref<JagString> Font::TAG_STR3;
jvm::Ref<JagString> Font::TAG_REG;
jvm::Ref<JagString> Font::TAG_STR2;
jvm::Ref<JagString> Font::buffer;
jvm::JArray<jvm::Ref<JagString> > Font::lines;
jvm::Ref<JagString> Font::ESCAPED_GT;
jvm::Ref<JagString> Font::ESCAPED_LT;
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

Font::Font(jvm::JArray<int8_t> data, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets, jvm::JArray<int> innerWidths, jvm::JArray<int> innerHeights) {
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

Font::Font(jvm::JArray<int8_t> data) {
    decode(data);
}

Font::~Font() {
}

jvm::Ref<JagString> Font::escape(jvm::Ref<JagString> str) {
    int len = str->length();
    int extra = 0;
    int i = 0;
    for (int j = 0; j < len; j++) {
        i = str->charAt(j);
        if ((i == 60) || (i == 62)) {
            extra += 3;
        }
    }
    jvm::Ref<JagString> result = JagString::allocate(len + extra);
    for (i = 0; i < len; i++) {
        int ch = str->charAt(i);
        if (ch == 60) {
            result->appendString(ESCAPED_LT);
        } else if (ch == 62) {
            result->appendString(ESCAPED_GT);
        } else {
            result->append(ch);
        }
    }
    return result;
}

int Font::calculateKerning(jvm::JArray<jvm::JArray<int8_t> > leftGlyphs, jvm::JArray<jvm::JArray<int8_t> > rightGlyphs, jvm::JArray<int> offsets, jvm::JArray<int> widths, jvm::JArray<int> heights, int leftIdx, int rightIdx) {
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
    jvm::JArray<int8_t> leftRow = rightGlyphs[leftIdx];
    jvm::JArray<int8_t> rightRow = leftGlyphs[rightIdx];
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

jvm::Ref<Font> Font::createFont(jvm::JArray<int8_t> data) {
    if (data == nullptr) {
        return nullptr;
    }
    jvm::Ref<Font> font;
    if (GlRenderer::enabled) {
        font = jvm::jnew<GlFont>(data, SpriteLoader::xOffsets, SpriteLoader::yOffsets, SpriteLoader::innerWidths, SpriteLoader::innerHeights, SpriteLoader::pixels);
    } else {
        font = jvm::jnew<SoftwareFont>(data, SpriteLoader::xOffsets, SpriteLoader::yOffsets, SpriteLoader::innerWidths, SpriteLoader::innerHeights, SpriteLoader::pixels);
    }
    SpriteLoader::clear();
    return font;
}

jvm::Ref<Font> Font::load(int fontId, jvm::Ref<Js5> spriteJs5, jvm::Ref<Js5> fontJs5) {
    return SpriteLoader::decode(spriteJs5, 0, fontId) ? createFont(fontJs5->fetchFile(fontId, 0)) : jvm::Ref<Font>();
}

int Font::drawInterfaceText(jvm::Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int alpha, int valign, int halign) {
    return renderParagraphAlpha(text, x, y, w, h, color, shadow, alpha, valign, halign);
}

void Font::render(jvm::Ref<JagString> text, int x, int y) {
    int baseY = y - lineHeight;
    int tagStart = -1;
    int prevChar = 0;
    int len = text->length();
    for (int i = 0; i < len; i++) {
        int ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            int iconIdx = 0;
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                if (tag->strEquals(TAG_LT)) {
                    ch = 60;
                } else if (tag->strEquals(TAG_GT)) {
                    ch = 62;
                } else if (tag->strEquals(TAG_NBSP)) {
                    ch = 160;
                } else if (tag->strEquals(TAB_SHY)) {
                    ch = 173;
                } else if (tag->strEquals(TAB_TIMES)) {
                    ch = 215;
                } else if (tag->strEquals(TAB_EURO)) {
                    ch = 128;
                } else if (tag->strEquals(TAB_COPY)) {
                    ch = 169;
                } else {
                    if (!tag->strEquals(TAG_REG)) {
                        if (tag->startsWith(TAG_IMG)) {
                            try {
                                iconIdx = tag->substring(4)->parseInt();
                                jvm::Ref<IndexedSprite> icon = nameIcons[iconIdx];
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

int Font::getMaxLineWidth(jvm::Ref<JagString> text, int maxWidth) {
    int lineCount = splitParagraph(text, jvm::JArray<int>{maxWidth}, lines);
    int maxW = 0;
    for (int i = 0; i < lineCount; i++) {
        int w = getStringWidth(lines[i]);
        if (w > maxW) {
            maxW = w;
        }
    }
    return maxW;
}

void Font::renderLeft(jvm::Ref<JagString> text, int x, int y, int color, int shadow) {
    if (text != nullptr) {
        setColors(color, shadow);
        render(text, x, y);
    }
}

int Font::getStringWidth(jvm::Ref<JagString> text) {
    if (text == nullptr) {
        return 0;
    }
    int tagStart = -1;
    int prevChar = 0;
    int totalWidth = 0;
    int len = text->length();
    for (int i = 0; i < len; i++) {
        int ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                if (tag->strEquals(TAG_LT)) {
                    ch = 60;
                } else if (tag->strEquals(TAG_GT)) {
                    ch = 62;
                } else if (tag->strEquals(TAG_NBSP)) {
                    ch = 160;
                } else if (tag->strEquals(TAB_SHY)) {
                    ch = 173;
                } else if (tag->strEquals(TAB_TIMES)) {
                    ch = 215;
                } else if (tag->strEquals(TAB_EURO)) {
                    ch = 128;
                } else if (tag->strEquals(TAB_COPY)) {
                    ch = 169;
                } else {
                    if (!tag->strEquals(TAG_REG)) {
                        if (tag->startsWith(TAG_IMG)) {
                            try {
                                int iconIdx = tag->substring(4)->parseInt();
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

int Font::renderWavyText(jvm::Ref<JagString> text, int x, int y, jvm::Ref<jvm::JRandom> random_, int seed) {
    if (text == nullptr) {
        return 0;
    }
    random_->setSeed((int64_t)seed);
    setColors(16777215, 0, (random_->nextInt() & 0x1F) + 192);
    int len = text->length();
    jvm::JArray<int> yOffsets = jvm::JArray<int>(len);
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

int Font::getParagraphLineCount(jvm::Ref<JagString> text, int width) {
    return splitParagraph(text, jvm::JArray<int>{width}, lines);
}

void Font::parseTag(jvm::Ref<JagString> tag) {
    try {
        if (tag->startsWith(TAG_COL1)) {
            colorOverride = tag->substring(4)->parseHexString(16);
        } else if (tag->strEquals(TAG_COL2)) {
            colorOverride = color;
        } else if (tag->startsWith(TAG_TRANS1)) {
            alphaOverride = tag->substring(6)->parseInt();
        } else if (tag->strEquals(TAG_TRANS2)) {
            alphaOverride = alpha;
        } else if (tag->startsWith(TAG_STR1)) {
            strikethroughColor = tag->substring(4)->parseHexString(16);
        } else if (tag->strEquals(TAG_STR2)) {
            strikethroughColor = 0x800000;
        } else if (tag->strEquals(TAG_STR3)) {
            strikethroughColor = -1;
        } else if (tag->startsWith(TAG_U1)) {
            underlineColor = tag->substring(2)->parseHexString(16);
        } else if (tag->strEquals(TAG_U2)) {
            underlineColor = 0;
        } else if (tag->strEquals(TAG_U3)) {
            underlineColor = -1;
        } else if (tag->startsWith(TAG_SHAD1)) {
            shadowColorOverride = tag->substring(5)->parseHexString(16);
        } else if (tag->strEquals(TAG_SHAD2)) {
            shadowColorOverride = 0;
        } else if (tag->strEquals(TAG_SHAD3)) {
            shadowColorOverride = shadowColor;
        } else if (tag->strEquals(TAG_BR)) {
            setColors(color, shadowColor, alpha);
        }
    } catch (const jvm::Exception&) {
    }
}

int Font::getGlyphWidth(int ch) {
    return glyphWidths[ch & 0xFF];
}

void Font::renderRight(jvm::Ref<JagString> string, int x, int y, int color, int shadow) {
    if (string != nullptr) {
        setColors(color, shadow);
        render(string, x - getStringWidth(string), y);
    }
}

void Font::justify(jvm::Ref<JagString> text, int lineWidth) {
    int spaceCount = 0;
    bool inTag = false;
    int len = text->length();
    for (int i = 0; i < len; i++) {
        int ch = text->charAt(i);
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

int Font::splitParagraph(jvm::Ref<JagString> text, jvm::JArray<int> widths, jvm::JArray<jvm::Ref<JagString> > result) {
    if (text == nullptr) {
        return 0;
    }
    buffer->setLength(0);
    int lineWidth = 0;
    int lineStart = 0;
    int breakPos = -1;
    int breakWidth = 0;
    int8_t breakTrim = (int8_t)0;
    int tagStart = -1;
    int prevChar = 0;
    int lineIdx = 0;
    int len = text->length();
    for (int i = 0; i < len; i++) {
        int ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                buffer->append(60);
                buffer->appendString(tag);
                buffer->append(62);
                if (tag->strEquals(TAG_BR)) {
                    if (result[lineIdx] == nullptr) {
                        result[lineIdx] = [&]() -> jvm::Ref<JagString> { jvm::Ref<JagString> seq1 = buffer->asString(); return seq1->substring(buffer->length(), lineStart); }();
                    } else {
                        result[lineIdx]->setLength(0);
                        result[lineIdx]->appendSubstring(buffer, lineStart, buffer->length());
                    }
                    lineIdx++;
                    lineStart = buffer->length();
                    lineWidth = 0;
                    breakPos = -1;
                    prevChar = 0;
                } else if (tag->strEquals(TAG_LT)) {
                    lineWidth += getGlyphWidth(60);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 60];
                    }
                    prevChar = 60;
                } else if (tag->strEquals(TAG_GT)) {
                    lineWidth += getGlyphWidth(62);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 62];
                    }
                    prevChar = 62;
                } else if (tag->strEquals(TAG_NBSP)) {
                    lineWidth += getGlyphWidth(160);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 160];
                    }
                    prevChar = 160;
                } else if (tag->strEquals(TAB_SHY)) {
                    lineWidth += getGlyphWidth(173);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 173];
                    }
                    prevChar = 173;
                } else if (tag->strEquals(TAB_TIMES)) {
                    lineWidth += getGlyphWidth(215);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 215];
                    }
                    prevChar = 215;
                } else if (tag->strEquals(TAB_EURO)) {
                    lineWidth += getGlyphWidth(128);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 128];
                    }
                    prevChar = 128;
                } else if (tag->strEquals(TAB_COPY)) {
                    lineWidth += getGlyphWidth(169);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 169];
                    }
                    prevChar = 169;
                } else if (tag->strEquals(TAG_REG)) {
                    lineWidth += getGlyphWidth(174);
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + 174];
                    }
                    prevChar = 174;
                } else if (tag->startsWith(TAG_IMG)) {
                    try {
                        int iconIdx = tag->substring(4)->parseInt();
                        lineWidth += nameIcons[iconIdx]->innerWidth;
                        prevChar = 0;
                    } catch (const jvm::Exception&) {
                    }
                }
                ch = 0;
            }
            if (tagStart == -1) {
                if (ch != 0) {
                    buffer->append(ch);
                    lineWidth += glyphWidths[ch];
                    if (kerning != nullptr && prevChar != 0) {
                        lineWidth += kerning[(prevChar << 8) + ch];
                    }
                    prevChar = ch;
                }
                if (ch == 32) {
                    breakPos = buffer->length();
                    breakWidth = lineWidth;
                    breakTrim = (int8_t)1;
                }
                if (widths != nullptr && lineWidth > widths[lineIdx < widths.length() ? lineIdx : widths.length() - 1] && breakPos >= 0) {
                    if (result[lineIdx] == nullptr) {
                        result[lineIdx] = buffer->asString()->substring(breakPos - breakTrim, lineStart);
                    } else {
                        result[lineIdx]->setLength(0);
                        result[lineIdx] = result[lineIdx]->appendSubstring(buffer, lineStart, breakPos - breakTrim);
                    }
                    lineIdx++;
                    lineStart = breakPos;
                    breakPos = -1;
                    lineWidth -= breakWidth;
                    prevChar = 0;
                }
                if (ch == 45) {
                    breakPos = buffer->length();
                    breakWidth = lineWidth;
                    breakTrim = (int8_t)0;
                }
            }
        }
    }
    if (buffer->length() > lineStart) {
        if (result[lineIdx] == nullptr) {
            result[lineIdx] = [&]() -> jvm::Ref<JagString> { jvm::Ref<JagString> seq2 = buffer->asString(); return seq2->substring(buffer->length(), lineStart); }();
        } else {
            result[lineIdx]->setLength(0);
            result[lineIdx] = result[lineIdx]->appendSubstring(buffer, lineStart, buffer->length());
        }
        lineIdx++;
    }
    return lineIdx;
}

void Font::renderShake(jvm::Ref<JagString> text, int x, int y, int color, int tick, int amplitude) {
    if (text == nullptr) {
        return;
    }
    setColors(color, 0);
    double wave = 7.0 - (double)amplitude / 8.0;
    if (wave < 0.0) {
        wave = 0.0;
    }
    int len = text->length();
    jvm::JArray<int> yOffsets = jvm::JArray<int>(len);
    for (int i = 0; i < len; i++) {
        yOffsets[i] = jvm::d2i((std::sin((double)i / 1.5 + (double)tick / 1.0) * wave));
    }
    renderOffset(text, x - getStringWidth(text) / 2, y, nullptr, yOffsets);
}

int Font::renderParagraphAlpha(jvm::Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, int lineSpacing) {
    if (text == nullptr) {
        return 0;
    }
    setColors(color, shadow, 256);
    if (lineSpacing == 0) {
        lineSpacing = lineHeight;
    }
    jvm::JArray<int> lineWidths = jvm::JArray<int>{w};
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

void Font::renderWave2(jvm::Ref<JagString> text, int x, int y, int color, int tick) {
    if (text == nullptr) {
        return;
    }
    setColors(color, 0);
    int len = text->length();
    jvm::JArray<int> xOffsets = jvm::JArray<int>(len);
    jvm::JArray<int> yOffsets = jvm::JArray<int>(len);
    for (int i = 0; i < len; i++) {
        xOffsets[i] = jvm::d2i((std::sin((double)i / 5.0 + (double)tick / 5.0) * 5.0));
        yOffsets[i] = jvm::d2i((std::sin((double)i / 3.0 + (double)tick / 5.0) * 5.0));
    }
    renderOffset(text, x - getStringWidth(text) / 2, y, xOffsets, yOffsets);
}

void Font::renderWave(jvm::Ref<JagString> text, int x, int y, int color, int tick) {
    if (text == nullptr) {
        return;
    }
    setColors(color, 0);
    int len = text->length();
    jvm::JArray<int> yOffsets = jvm::JArray<int>(len);
    for (int i = 0; i < len; i++) {
        yOffsets[i] = jvm::d2i((std::sin((double)i / 2.0 + (double)tick / 5.0) * 5.0));
    }
    renderOffset(text, x - getStringWidth(text) / 2, y, nullptr, yOffsets);
}

void Font::setNameIcons(jvm::JArray<jvm::Ref<IndexedSprite> > icons, jvm::JArray<int> heights) {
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

void Font::renderCenter(jvm::Ref<JagString> text, int x, int y, int color, int shadow) {
    if (text != nullptr) {
        setColors(color, shadow);
        render(text, x - getStringWidth(text) / 2, y);
    }
}

void Font::decode(jvm::JArray<int8_t> data) {
    glyphWidths = jvm::JArray<int>(256);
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
    jvm::JArray<int> glyphHeights = jvm::JArray<int>(256);
    jvm::JArray<int> glyphWidthArr = jvm::JArray<int>(256);
    int i = 0;
    for (i = 0; i < 256; i++) {
        glyphHeights[i] = data[pos++] & 0xFF;
    }
    for (i = 0; i < 256; i++) {
        glyphWidthArr[i] = data[pos++] & 0xFF;
    }
    jvm::JArray<jvm::JArray<int8_t> > rightGlyphs = jvm::JArray<jvm::JArray<int8_t> >(256);
    int k = 0;
    for (int j = 0; j < 256; j++) {
        rightGlyphs[j] = jvm::JArray<int8_t>(glyphHeights[j]);
        int8_t acc = (int8_t)0;
        for (k = 0; k < rightGlyphs[j].length(); k++) {
            acc += data[pos++];
            rightGlyphs[j][k] = acc;
        }
    }
    jvm::JArray<jvm::JArray<int8_t> > leftGlyphs = jvm::JArray<jvm::JArray<int8_t> >(256);
    int m = 0;
    for (m = 0; m < 256; m++) {
        leftGlyphs[m] = jvm::JArray<int8_t>(glyphHeights[m]);
        int8_t acc = (int8_t)0;
        for (int n = 0; n < leftGlyphs[m].length(); n++) {
            acc += data[pos++];
            leftGlyphs[m][n] = acc;
        }
    }
    kerning = jvm::JArray<int8_t>(65536);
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

int Font::renderWavyTextAligned(jvm::Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, jvm::Ref<jvm::JRandom> random_, int seed, jvm::JArray<int> bounds) {
    if (text == nullptr) {
        return 0;
    }
    random_->setSeed((int64_t)seed);
    setColors(color, shadow, (random_->nextInt() & 0x1F) + 192);
    int len = text->length();
    jvm::JArray<int> xOffsets = jvm::JArray<int>(len);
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

void Font::renderOffset(jvm::Ref<JagString> text, int x, int y, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets) {
    int baseY = y - lineHeight;
    int tagStart = -1;
    int prevChar = 0;
    int charIdx = 0;
    int len = text->length();
    for (int i = 0; i < len; i++) {
        int ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            int xOff = 0;
            int yOff = 0;
            int iconIdx = 0;
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                if (tag->strEquals(TAG_LT)) {
                    ch = 60;
                } else if (tag->strEquals(TAG_GT)) {
                    ch = 62;
                } else if (tag->strEquals(TAG_NBSP)) {
                    ch = 160;
                } else if (tag->strEquals(TAB_SHY)) {
                    ch = 173;
                } else if (tag->strEquals(TAB_TIMES)) {
                    ch = 215;
                } else if (tag->strEquals(TAB_EURO)) {
                    ch = 128;
                } else if (tag->strEquals(TAB_COPY)) {
                    ch = 169;
                } else {
                    if (!tag->strEquals(TAG_REG)) {
                        if (tag->startsWith(TAG_IMG)) {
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
                                iconIdx = tag->substring(4)->parseInt();
                                jvm::Ref<IndexedSprite> icon = nameIcons[iconIdx];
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

// static initializers, in Java's textual order
void Font::clinit() {
    TAG_GT = JagString::parse(jvm::String("gt"));
    TAG_LT = JagString::parse(jvm::String("lt"));
    TAG_SHAD1 = JagString::parse(jvm::String("shad="));
    TAB_SHY = JagString::parse(jvm::String("shy"));
    TAG_TRANS1 = JagString::parse(jvm::String("trans="));
    TAG_U1 = JagString::parse(jvm::String("u="));
    TAG_STR1 = JagString::parse(jvm::String("str="));
    TAB_EURO = JagString::parse(jvm::String("euro"));
    TAG_COL2 = JagString::parse(jvm::String(")4col"));
    TAG_SHAD3 = JagString::parse(jvm::String(")4shad"));
    TAG_COL1 = JagString::parse(jvm::String("col="));
    TAG_U2 = JagString::parse(jvm::String("u"));
    TAB_TIMES = JagString::parse(jvm::String("times"));
    TAG_TRANS2 = JagString::parse(jvm::String(")4trans"));
    TAG_NBSP = JagString::parse(jvm::String("nbsp"));
    TAG_U3 = JagString::parse(jvm::String(")4u"));
    TAG_BR = JagString::parse(jvm::String("br"));
    TAG_SHAD2 = JagString::parse(jvm::String("shad"));
    TAG_IMG = JagString::parse(jvm::String("img="));
    TAB_COPY = JagString::parse(jvm::String("copy"));
    TAG_STR3 = JagString::parse(jvm::String(")4str"));
    TAG_REG = JagString::parse(jvm::String("reg"));
    TAG_STR2 = JagString::parse(jvm::String("str"));
    buffer = JagString::allocate(100);
    lines = jvm::JArray<jvm::Ref<JagString> >(100);
    ESCAPED_GT = JagString::parse(jvm::String("<gt>"));
    ESCAPED_LT = JagString::parse(jvm::String("<lt>"));
}

} // namespace rt4
