// rt4/Font.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Font ------------------------------------------------------------------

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
jint Font::strikethroughColor = -1;
jint Font::underlineColor = -1;
jint Font::extraSpaceWidth = 0;
jint Font::color = 0;
jint Font::alphaOverride = 256;
jint Font::alpha = 256;
jint Font::shadowColor = -1;
jint Font::shadowColorOverride = -1;
jint Font::colorOverride = 0;
jint Font::spaceWidth = 0;

// client!rk.<init> ([B[I[I[I[I)V
Font::Font(jvm::JArray<jbyte> data, jvm::JArray<jint> xOffsets, jvm::JArray<jint> yOffsets, jvm::JArray<jint> innerWidths, jvm::JArray<jint> innerHeights) {
    this->spriteXOffsets = xOffsets;
    this->spriteYOffsets = yOffsets;
    this->spriteInnerWidths = innerWidths;
    this->spriteInnerHeights = innerHeights;
    this->decode(data);
    jint minTop = 2147483647;
    jint maxBottom = JINT_MIN;
    for (jint i = 0; i < 256; i++) {
        if (this->spriteYOffsets[i] < minTop && this->spriteInnerHeights[i] != 0) {
            minTop = this->spriteYOffsets[i];
        }
        if (this->spriteYOffsets[i] + this->spriteInnerHeights[i] > maxBottom) {
            maxBottom = this->spriteYOffsets[i] + this->spriteInnerHeights[i];
        }
    }
    this->paragraphTopPadding = this->lineHeight - minTop;
    this->paragraphBottomPadding = maxBottom - this->lineHeight;
}

// client!rk.<init> ([B)V
Font::Font(jvm::JArray<jbyte> data) {
    this->decode(data);
}

Font::Font(jvm::Uninit u) {
    (void)u;
}

Font::~Font() {
}

// client!rk.c (Lclient!na;)Lclient!na;
jvm::Ref<JagString> Font::escape(jvm::Ref<JagString> str) {
    jint len = str->length();
    jint extra = 0;
    jint i = 0;
    for (jint j = 0; j < len; j++) {
        i = str->charAt(j);
        if ((i == 60) || (i == 62)) {
            extra += 3;
        }
    }
    jvm::Ref<JagString> result = JagString::allocate(len + extra);
    for (i = 0; i < len; i++) {
        jint ch = str->charAt(i);
        if (ch == 60) {
            result->appendString(Font::ESCAPED_LT);
        } else if (ch == 62) {
            result->appendString(Font::ESCAPED_GT);
        } else {
            result->append(ch);
        }
    }
    return result;
}

// client!rk.a ([[B[[B[I[I[III)I
jint Font::calculateKerning(jvm::JArray<jvm::JArray<jbyte> > leftGlyphs, jvm::JArray<jvm::JArray<jbyte> > rightGlyphs, jvm::JArray<jint> offsets, jvm::JArray<jint> widths, jvm::JArray<jint> heights, jint leftIdx, jint rightIdx) {
    jint leftTop = offsets[leftIdx];
    jint leftBottom = leftTop + heights[leftIdx];
    jint rightTop = offsets[rightIdx];
    jint rightBottom = rightTop + heights[rightIdx];
    jint top = leftTop;
    if (rightTop > leftTop) {
        top = rightTop;
    }
    jint bottom = leftBottom;
    if (rightBottom < leftBottom) {
        bottom = rightBottom;
    }
    jint minKern = widths[leftIdx];
    if (widths[rightIdx] < minKern) {
        minKern = widths[rightIdx];
    }
    jvm::JArray<jbyte> leftRow = rightGlyphs[leftIdx];
    jvm::JArray<jbyte> rightRow = leftGlyphs[rightIdx];
    jint leftOff = top - leftTop;
    jint rightOff = top - rightTop;
    for (jint y = top; y < bottom; y++) {
        jint kern = [&]() -> jint { jbyte seq1 = leftRow[leftOff++]; return seq1 + rightRow[rightOff++]; }();
        if (kern < minKern) {
            minKern = kern;
        }
    }
    return -minKern;
}

// client!ce.a (I[B)Lclient!rk;
jvm::Ref<Font> Font::createFont(jvm::JArray<jbyte> data) {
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

// client!k.a (IIBLclient!ve;Lclient!ve;)Lclient!rk;
jvm::Ref<Font> Font::load(jint fontId, jvm::Ref<Js5> spriteJs5, jvm::Ref<Js5> fontJs5) {
    return SpriteLoader::decode(spriteJs5, 0, fontId) ? Font::createFont(fontJs5->fetchFile(fontId, 0)) : jvm::Ref<Font>();
}

// client!rk.a (Lclient!na;IIIIIIIII)I
jint Font::drawInterfaceText(jvm::Ref<JagString> text, jint x, jint y, jint w, jint h, jint color, jint shadow, jint alpha, jint valign, jint halign) {
    return this->renderParagraphAlpha(text, x, y, w, h, color, shadow, alpha, valign, halign);
}

// client!rk.a (Lclient!na;II)V
void Font::render(jvm::Ref<JagString> text, jint x, jint y) {
    jint baseY = y - this->lineHeight;
    jint tagStart = -1;
    jint prevChar = 0;
    jint len = text->length();
    for (jint i = 0; i < len; i++) {
        jint ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            jint iconIdx = 0;
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                if (tag->strEquals(Font::TAG_LT)) {
                    ch = 60;
                } else if (tag->strEquals(Font::TAG_GT)) {
                    ch = 62;
                } else if (tag->strEquals(Font::TAG_NBSP)) {
                    ch = 160;
                } else if (tag->strEquals(Font::TAB_SHY)) {
                    ch = 173;
                } else if (tag->strEquals(Font::TAB_TIMES)) {
                    ch = 215;
                } else if (tag->strEquals(Font::TAB_EURO)) {
                    ch = 128;
                } else if (tag->strEquals(Font::TAB_COPY)) {
                    ch = 169;
                } else {
                    if (!tag->strEquals(Font::TAG_REG)) {
                        if (tag->startsWith(Font::TAG_IMG)) {
                            try {
                                iconIdx = tag->substring(4)->parseInt();
                                jvm::Ref<IndexedSprite> icon = this->nameIcons[iconIdx];
                                jint iconHeight = this->nameIconHeights == nullptr ? icon->innerHeight : this->nameIconHeights[iconIdx];
                                if (Font::alphaOverride == 256) {
                                    icon->renderTransparent(x, baseY + this->lineHeight - iconHeight);
                                } else {
                                    icon->renderAlpha(x, baseY + this->lineHeight - iconHeight, Font::alphaOverride);
                                }
                                x += icon->innerWidth;
                                prevChar = 0;
                            } catch (const jvm::Exception&) {
                            }
                        } else {
                            this->parseTag(tag);
                        }
                        continue;
                    }
                    ch = 174;
                }
            }
            if (tagStart == -1) {
                if (this->kerning != nullptr && prevChar != 0) {
                    x += this->kerning[(prevChar << 8) + ch];
                }
                jint glyphW = this->spriteInnerWidths[ch];
                iconIdx = this->spriteInnerHeights[ch];
                if (ch == 32) {
                    if (Font::spaceWidth > 0) {
                        Font::extraSpaceWidth += Font::spaceWidth;
                        x += Font::extraSpaceWidth >> 8;
                        Font::extraSpaceWidth &= 0xFF;
                    }
                } else if (Font::alphaOverride == 256) {
                    if (Font::shadowColorOverride != -1) {
                        this->renderGlyph(ch, x + this->spriteXOffsets[ch] + 1, baseY + this->spriteYOffsets[ch] + 1, glyphW, iconIdx, Font::shadowColorOverride);
                    }
                    this->renderGlyph(ch, x + this->spriteXOffsets[ch], baseY + this->spriteYOffsets[ch], glyphW, iconIdx, Font::colorOverride);
                } else {
                    if (Font::shadowColorOverride != -1) {
                        this->renderGlyphTransparent(ch, x + this->spriteXOffsets[ch] + 1, baseY + this->spriteYOffsets[ch] + 1, glyphW, iconIdx, Font::shadowColorOverride, Font::alphaOverride);
                    }
                    this->renderGlyphTransparent(ch, x + this->spriteXOffsets[ch], baseY + this->spriteYOffsets[ch], glyphW, iconIdx, Font::colorOverride, Font::alphaOverride);
                }
                jint advanceW = this->glyphWidths[ch];
                if (Font::strikethroughColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + jvm::d2i(((jdouble)this->lineHeight * 0.7)), advanceW, Font::strikethroughColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + jvm::d2i(((jdouble)this->lineHeight * 0.7)), advanceW, Font::strikethroughColor);
                    }
                }
                if (Font::underlineColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + this->lineHeight + 1, advanceW, Font::underlineColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + this->lineHeight + 1, advanceW, Font::underlineColor);
                    }
                }
                x += advanceW;
                prevChar = ch;
            }
        }
    }
}

// client!rk.b (Lclient!na;I)I
jint Font::getMaxLineWidth(jvm::Ref<JagString> text, jint maxWidth) {
    jint lineCount = this->splitParagraph(text, jvm::JArray<jint>{maxWidth}, Font::lines);
    jint maxW = 0;
    for (jint i = 0; i < lineCount; i++) {
        jint w = this->getStringWidth(Font::lines[i]);
        if (w > maxW) {
            maxW = w;
        }
    }
    return maxW;
}

// client!rk.a (Lclient!na;IIII)V
void Font::renderLeft(jvm::Ref<JagString> text, jint x, jint y, jint color, jint shadow) {
    if (text != nullptr) {
        this->setColors(color, shadow);
        this->render(text, x, y);
    }
}

// client!rk.a (Lclient!na;)I
jint Font::getStringWidth(jvm::Ref<JagString> text) {
    if (text == nullptr) {
        return 0;
    }
    jint tagStart = -1;
    jint prevChar = 0;
    jint totalWidth = 0;
    jint len = text->length();
    for (jint i = 0; i < len; i++) {
        jint ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                if (tag->strEquals(Font::TAG_LT)) {
                    ch = 60;
                } else if (tag->strEquals(Font::TAG_GT)) {
                    ch = 62;
                } else if (tag->strEquals(Font::TAG_NBSP)) {
                    ch = 160;
                } else if (tag->strEquals(Font::TAB_SHY)) {
                    ch = 173;
                } else if (tag->strEquals(Font::TAB_TIMES)) {
                    ch = 215;
                } else if (tag->strEquals(Font::TAB_EURO)) {
                    ch = 128;
                } else if (tag->strEquals(Font::TAB_COPY)) {
                    ch = 169;
                } else {
                    if (!tag->strEquals(Font::TAG_REG)) {
                        if (tag->startsWith(Font::TAG_IMG)) {
                            try {
                                jint iconIdx = tag->substring(4)->parseInt();
                                totalWidth += this->nameIcons[iconIdx]->innerWidth;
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
                totalWidth += this->glyphWidths[ch];
                if (this->kerning != nullptr && prevChar != 0) {
                    totalWidth += this->kerning[(prevChar << 8) + ch];
                }
                prevChar = ch;
            }
        }
    }
    return totalWidth;
}

// client!rk.a (Lclient!na;IIIILjava/util/Random;I)I
jint Font::renderWavyText(jvm::Ref<JagString> text, jint x, jint y, jvm::Ref<jvm::JRandom> random_, jint seed) {
    if (text == nullptr) {
        return 0;
    }
    random_->setSeed((jlong)seed);
    this->setColors(16777215, 0, (random_->nextInt() & 0x1F) + 192);
    jint len = text->length();
    jvm::JArray<jint> yOffsets = jvm::JArray<jint>(len);
    jint maxOffset = 0;
    for (jint i = 0; i < len; i++) {
        yOffsets[i] = maxOffset;
        if ((random_->nextInt() & 0x3) == 0) {
            maxOffset++;
        }
    }
    this->renderOffset(text, x, y, yOffsets, nullptr);
    return maxOffset;
}

// client!rk.c (Lclient!na;I)I
jint Font::getParagraphLineCount(jvm::Ref<JagString> text, jint width) {
    return this->splitParagraph(text, jvm::JArray<jint>{width}, Font::lines);
}

// client!rk.b (Lclient!na;)V
void Font::parseTag(jvm::Ref<JagString> tag) {
    try {
        if (tag->startsWith(Font::TAG_COL1)) {
            Font::colorOverride = tag->substring(4)->parseHexString(16);
        } else if (tag->strEquals(Font::TAG_COL2)) {
            Font::colorOverride = Font::color;
        } else if (tag->startsWith(Font::TAG_TRANS1)) {
            Font::alphaOverride = tag->substring(6)->parseInt();
        } else if (tag->strEquals(Font::TAG_TRANS2)) {
            Font::alphaOverride = Font::alpha;
        } else if (tag->startsWith(Font::TAG_STR1)) {
            Font::strikethroughColor = tag->substring(4)->parseHexString(16);
        } else if (tag->strEquals(Font::TAG_STR2)) {
            Font::strikethroughColor = 0x800000;
        } else if (tag->strEquals(Font::TAG_STR3)) {
            Font::strikethroughColor = -1;
        } else if (tag->startsWith(Font::TAG_U1)) {
            Font::underlineColor = tag->substring(2)->parseHexString(16);
        } else if (tag->strEquals(Font::TAG_U2)) {
            Font::underlineColor = 0;
        } else if (tag->strEquals(Font::TAG_U3)) {
            Font::underlineColor = -1;
        } else if (tag->startsWith(Font::TAG_SHAD1)) {
            Font::shadowColorOverride = tag->substring(5)->parseHexString(16);
        } else if (tag->strEquals(Font::TAG_SHAD2)) {
            Font::shadowColorOverride = 0;
        } else if (tag->strEquals(Font::TAG_SHAD3)) {
            Font::shadowColorOverride = Font::shadowColor;
        } else if (tag->strEquals(Font::TAG_BR)) {
            this->setColors(Font::color, Font::shadowColor, Font::alpha);
        }
    } catch (const jvm::Exception&) {
    }
}

// client!rk.d (I)I
jint Font::getGlyphWidth(jint ch) {
    return this->glyphWidths[ch & 0xFF];
}

// client!rk.b (Lclient!na;IIII)V
void Font::renderRight(jvm::Ref<JagString> string, jint x, jint y, jint color, jint shadow) {
    if (string != nullptr) {
        this->setColors(color, shadow);
        this->render(string, x - this->getStringWidth(string), y);
    }
}

// client!rk.d (Lclient!na;I)V
void Font::justify(jvm::Ref<JagString> text, jint lineWidth) {
    jint spaceCount = 0;
    jboolean inTag = false;
    jint len = text->length();
    for (jint i = 0; i < len; i++) {
        jint ch = text->charAt(i);
        if (ch == 60) {
            inTag = true;
        } else if (ch == 62) {
            inTag = false;
        } else if (!inTag && ch == 32) {
            spaceCount++;
        }
    }
    if (spaceCount > 0) {
        Font::spaceWidth = jvm::idiv(((lineWidth - this->getStringWidth(text)) << 8), spaceCount);
    }
}

// client!rk.a (Lclient!na;[I[Lclient!na;)I
jint Font::splitParagraph(jvm::Ref<JagString> text, jvm::JArray<jint> widths, jvm::JArray<jvm::Ref<JagString> > result) {
    if (text == nullptr) {
        return 0;
    }
    Font::buffer->setLength(0);
    jint lineWidth = 0;
    jint lineStart = 0;
    jint breakPos = -1;
    jint breakWidth = 0;
    jbyte breakTrim = (jbyte)0;
    jint tagStart = -1;
    jint prevChar = 0;
    jint lineIdx = 0;
    jint len = text->length();
    for (jint i = 0; i < len; i++) {
        jint ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                Font::buffer->append(60);
                Font::buffer->appendString(tag);
                Font::buffer->append(62);
                if (tag->strEquals(Font::TAG_BR)) {
                    if (result[lineIdx] == nullptr) {
                        result[lineIdx] = [&]() -> jvm::Ref<JagString> { jvm::Ref<JagString> seq1 = Font::buffer->asString(); return seq1->substring(Font::buffer->length(), lineStart); }();
                    } else {
                        result[lineIdx]->setLength(0);
                        result[lineIdx]->appendSubstring(Font::buffer, lineStart, Font::buffer->length());
                    }
                    lineIdx++;
                    lineStart = Font::buffer->length();
                    lineWidth = 0;
                    breakPos = -1;
                    prevChar = 0;
                } else if (tag->strEquals(Font::TAG_LT)) {
                    lineWidth += this->getGlyphWidth(60);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 60];
                    }
                    prevChar = 60;
                } else if (tag->strEquals(Font::TAG_GT)) {
                    lineWidth += this->getGlyphWidth(62);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 62];
                    }
                    prevChar = 62;
                } else if (tag->strEquals(Font::TAG_NBSP)) {
                    lineWidth += this->getGlyphWidth(160);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 160];
                    }
                    prevChar = 160;
                } else if (tag->strEquals(Font::TAB_SHY)) {
                    lineWidth += this->getGlyphWidth(173);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 173];
                    }
                    prevChar = 173;
                } else if (tag->strEquals(Font::TAB_TIMES)) {
                    lineWidth += this->getGlyphWidth(215);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 215];
                    }
                    prevChar = 215;
                } else if (tag->strEquals(Font::TAB_EURO)) {
                    lineWidth += this->getGlyphWidth(128);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 128];
                    }
                    prevChar = 128;
                } else if (tag->strEquals(Font::TAB_COPY)) {
                    lineWidth += this->getGlyphWidth(169);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 169];
                    }
                    prevChar = 169;
                } else if (tag->strEquals(Font::TAG_REG)) {
                    lineWidth += this->getGlyphWidth(174);
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + 174];
                    }
                    prevChar = 174;
                } else if (tag->startsWith(Font::TAG_IMG)) {
                    try {
                        jint iconIdx = tag->substring(4)->parseInt();
                        lineWidth += this->nameIcons[iconIdx]->innerWidth;
                        prevChar = 0;
                    } catch (const jvm::Exception&) {
                    }
                }
                ch = 0;
            }
            if (tagStart == -1) {
                if (ch != 0) {
                    Font::buffer->append(ch);
                    lineWidth += this->glyphWidths[ch];
                    if (this->kerning != nullptr && prevChar != 0) {
                        lineWidth += this->kerning[(prevChar << 8) + ch];
                    }
                    prevChar = ch;
                }
                if (ch == 32) {
                    breakPos = Font::buffer->length();
                    breakWidth = lineWidth;
                    breakTrim = (jbyte)1;
                }
                if (widths != nullptr && lineWidth > widths[lineIdx < widths.length() ? lineIdx : widths.length() - 1] && breakPos >= 0) {
                    if (result[lineIdx] == nullptr) {
                        result[lineIdx] = Font::buffer->asString()->substring(breakPos - breakTrim, lineStart);
                    } else {
                        result[lineIdx]->setLength(0);
                        result[lineIdx] = result[lineIdx]->appendSubstring(Font::buffer, lineStart, breakPos - breakTrim);
                    }
                    lineIdx++;
                    lineStart = breakPos;
                    breakPos = -1;
                    lineWidth -= breakWidth;
                    prevChar = 0;
                }
                if (ch == 45) {
                    breakPos = Font::buffer->length();
                    breakWidth = lineWidth;
                    breakTrim = (jbyte)0;
                }
            }
        }
    }
    if (Font::buffer->length() > lineStart) {
        if (result[lineIdx] == nullptr) {
            result[lineIdx] = [&]() -> jvm::Ref<JagString> { jvm::Ref<JagString> seq2 = Font::buffer->asString(); return seq2->substring(Font::buffer->length(), lineStart); }();
        } else {
            result[lineIdx]->setLength(0);
            result[lineIdx] = result[lineIdx]->appendSubstring(Font::buffer, lineStart, Font::buffer->length());
        }
        lineIdx++;
    }
    return lineIdx;
}

// client!rk.a (Lclient!na;IIIIII)V
void Font::renderShake(jvm::Ref<JagString> text, jint x, jint y, jint color, jint tick, jint amplitude) {
    if (text == nullptr) {
        return;
    }
    this->setColors(color, 0);
    jdouble wave = 7.0 - (jdouble)amplitude / 8.0;
    if (wave < 0.0) {
        wave = 0.0;
    }
    jint len = text->length();
    jvm::JArray<jint> yOffsets = jvm::JArray<jint>(len);
    for (jint i = 0; i < len; i++) {
        yOffsets[i] = jvm::d2i((std::sin((jdouble)i / 1.5 + (jdouble)tick / 1.0) * wave));
    }
    this->renderOffset(text, x - this->getStringWidth(text) / 2, y, nullptr, yOffsets);
}

// client!rk.a (Lclient!na;IIIIIIIIII)I
jint Font::renderParagraphAlpha(jvm::Ref<JagString> text, jint x, jint y, jint w, jint h, jint color, jint shadow, jint halign, jint valign, jint lineSpacing) {
    if (text == nullptr) {
        return 0;
    }
    this->setColors(color, shadow, 256);
    if (lineSpacing == 0) {
        lineSpacing = this->lineHeight;
    }
    jvm::JArray<jint> lineWidths = jvm::JArray<jint>{w};
    if (h < this->paragraphTopPadding + this->paragraphBottomPadding + lineSpacing && h < lineSpacing + lineSpacing) {
        lineWidths = nullptr;
    }
    jint lineCount = this->splitParagraph(text, lineWidths, Font::lines);
    if (valign == 3 && lineCount == 1) {
        valign = 1;
    }
    jint curY = 0;
    jint i = 0;
    if (valign == 0) {
        curY = y + this->paragraphTopPadding;
    } else if (valign == 1) {
        curY = y + this->paragraphTopPadding + (h - this->paragraphTopPadding - this->paragraphBottomPadding - (lineCount - 1) * lineSpacing) / 2;
    } else if (valign == 2) {
        curY = y + h - this->paragraphBottomPadding - (lineCount - 1) * lineSpacing;
    } else {
        i = jvm::idiv((h - this->paragraphTopPadding - this->paragraphBottomPadding - (lineCount - 1) * lineSpacing), (lineCount + 1));
        if (i < 0) {
            i = 0;
        }
        curY = y + this->paragraphTopPadding + i;
        lineSpacing += i;
    }
    for (i = 0; i < lineCount; i++) {
        if (halign == 0) {
            this->render(Font::lines[i], x, curY);
        } else if (halign == 1) {
            this->render(Font::lines[i], x + (w - this->getStringWidth(Font::lines[i])) / 2, curY);
        } else if (halign == 2) {
            this->render(Font::lines[i], x + w - this->getStringWidth(Font::lines[i]), curY);
        } else if (i == lineCount - 1) {
            this->render(Font::lines[i], x, curY);
        } else {
            this->justify(Font::lines[i], w);
            this->render(Font::lines[i], x, curY);
            Font::spaceWidth = 0;
        }
        curY += lineSpacing;
    }
    return lineCount;
}

// client!rk.a (Lclient!na;IIIII)V
void Font::renderWave2(jvm::Ref<JagString> text, jint x, jint y, jint color, jint tick) {
    if (text == nullptr) {
        return;
    }
    this->setColors(color, 0);
    jint len = text->length();
    jvm::JArray<jint> xOffsets = jvm::JArray<jint>(len);
    jvm::JArray<jint> yOffsets = jvm::JArray<jint>(len);
    for (jint i = 0; i < len; i++) {
        xOffsets[i] = jvm::d2i((std::sin((jdouble)i / 5.0 + (jdouble)tick / 5.0) * 5.0));
        yOffsets[i] = jvm::d2i((std::sin((jdouble)i / 3.0 + (jdouble)tick / 5.0) * 5.0));
    }
    this->renderOffset(text, x - this->getStringWidth(text) / 2, y, xOffsets, yOffsets);
}

// client!rk.b (Lclient!na;IIIII)V
void Font::renderWave(jvm::Ref<JagString> text, jint x, jint y, jint color, jint tick) {
    if (text == nullptr) {
        return;
    }
    this->setColors(color, 0);
    jint len = text->length();
    jvm::JArray<jint> yOffsets = jvm::JArray<jint>(len);
    for (jint i = 0; i < len; i++) {
        yOffsets[i] = jvm::d2i((std::sin((jdouble)i / 2.0 + (jdouble)tick / 5.0) * 5.0));
    }
    this->renderOffset(text, x - this->getStringWidth(text) / 2, y, nullptr, yOffsets);
}

// client!rk.a ([Lclient!ok;[I)V
void Font::setNameIcons(jvm::JArray<jvm::Ref<IndexedSprite> > icons, jvm::JArray<jint> heights) {
    if (heights != nullptr && heights.length() != icons.length()) {
        throw jvm::IllegalArgumentException();
    }
    this->nameIcons = icons;
    this->nameIconHeights = heights;
}

// client!rk.c (II)V
void Font::setColors(jint rgb, jint shadow) {
    Font::strikethroughColor = -1;
    Font::underlineColor = -1;
    Font::shadowColor = shadow;
    Font::shadowColorOverride = shadow;
    Font::color = rgb;
    Font::colorOverride = rgb;
    Font::alpha = 256;
    Font::alphaOverride = 256;
    Font::spaceWidth = 0;
    Font::extraSpaceWidth = 0;
}

// client!rk.c (Lclient!na;IIII)V
void Font::renderCenter(jvm::Ref<JagString> text, jint x, jint y, jint color, jint shadow) {
    if (text != nullptr) {
        this->setColors(color, shadow);
        this->render(text, x - this->getStringWidth(text) / 2, y);
    }
}

// client!rk.a ([B)V
void Font::decode(jvm::JArray<jbyte> data) {
    this->glyphWidths = jvm::JArray<jint>(256);
    jint pos = 0;
    if (data.length() == 257) {
        for (pos = 0; pos < this->glyphWidths.length(); pos++) {
            this->glyphWidths[pos] = data[pos] & 0xFF;
        }
        this->lineHeight = data[256] & 0xFF;
        return;
    }
    pos = 0;
    for (jint i = 0; i < 256; i++) {
        this->glyphWidths[i] = data[pos++] & 0xFF;
    }
    jvm::JArray<jint> glyphHeights = jvm::JArray<jint>(256);
    jvm::JArray<jint> glyphWidthArr = jvm::JArray<jint>(256);
    jint i = 0;
    for (i = 0; i < 256; i++) {
        glyphHeights[i] = data[pos++] & 0xFF;
    }
    for (i = 0; i < 256; i++) {
        glyphWidthArr[i] = data[pos++] & 0xFF;
    }
    jvm::JArray<jvm::JArray<jbyte> > rightGlyphs = jvm::JArray<jvm::JArray<jbyte> >(256);
    jint k = 0;
    for (jint j = 0; j < 256; j++) {
        rightGlyphs[j] = jvm::JArray<jbyte>(glyphHeights[j]);
        jbyte acc = (jbyte)0;
        for (k = 0; k < rightGlyphs[j].length(); k++) {
            acc += data[pos++];
            rightGlyphs[j][k] = acc;
        }
    }
    jvm::JArray<jvm::JArray<jbyte> > leftGlyphs = jvm::JArray<jvm::JArray<jbyte> >(256);
    jint m = 0;
    for (m = 0; m < 256; m++) {
        leftGlyphs[m] = jvm::JArray<jbyte>(glyphHeights[m]);
        jbyte acc = (jbyte)0;
        for (jint n = 0; n < leftGlyphs[m].length(); n++) {
            acc += data[pos++];
            leftGlyphs[m][n] = acc;
        }
    }
    this->kerning = jvm::JArray<jbyte>(65536);
    for (m = 0; m < 256; m++) {
        if (m != 32 && m != 160) {
            for (k = 0; k < 256; k++) {
                if (k != 32 && k != 160) {
                    this->kerning[(m << 8) + k] = (jbyte)Font::calculateKerning(rightGlyphs, leftGlyphs, glyphWidthArr, this->glyphWidths, glyphHeights, m, k);
                }
            }
        }
    }
    this->lineHeight = glyphWidthArr[32] + glyphHeights[32];
}

// client!rk.a (III)V
void Font::setColors(jint rgb, jint shadow, jint a) {
    Font::strikethroughColor = -1;
    Font::underlineColor = -1;
    Font::shadowColor = shadow;
    Font::shadowColorOverride = shadow;
    Font::color = rgb;
    Font::colorOverride = rgb;
    Font::alpha = a;
    Font::alphaOverride = a;
    Font::spaceWidth = 0;
    Font::extraSpaceWidth = 0;
}

// client!rk.a (Lclient!na;IIIIIIIILjava/util/Random;I[I)I
jint Font::renderWavyTextAligned(jvm::Ref<JagString> text, jint x, jint y, jint w, jint h, jint color, jint shadow, jint halign, jint valign, jvm::Ref<jvm::JRandom> random_, jint seed, jvm::JArray<jint> bounds) {
    if (text == nullptr) {
        return 0;
    }
    random_->setSeed((jlong)seed);
    this->setColors(color, shadow, (random_->nextInt() & 0x1F) + 192);
    jint len = text->length();
    jvm::JArray<jint> xOffsets = jvm::JArray<jint>(len);
    jint maxOffset = 0;
    jint i = 0;
    for (i = 0; i < len; i++) {
        xOffsets[i] = maxOffset;
        if ((random_->nextInt() & 0x3) == 0) {
            maxOffset++;
        }
    }
    i = x;
    jint curY = y + this->paragraphTopPadding;
    jint totalW = -1;
    if (valign == 1) {
        curY += (h - this->paragraphTopPadding - this->paragraphBottomPadding) / 2;
    } else if (valign == 2) {
        curY = y + h - this->paragraphBottomPadding;
    }
    if (halign == 1) {
        totalW = this->getStringWidth(text) + maxOffset;
        i = x + (w - totalW) / 2;
    } else if (halign == 2) {
        totalW = this->getStringWidth(text) + maxOffset;
        i = x + w - totalW;
    }
    this->renderOffset(text, i, curY, xOffsets, nullptr);
    if (bounds != nullptr) {
        if (totalW == -1) {
            totalW = this->getStringWidth(text) + maxOffset;
        }
        bounds[0] = i;
        bounds[1] = curY - this->paragraphTopPadding;
        bounds[2] = totalW;
        bounds[3] = this->paragraphTopPadding + this->paragraphBottomPadding;
    }
    return maxOffset;
}

// client!rk.a (Lclient!na;II[I[I)V
void Font::renderOffset(jvm::Ref<JagString> text, jint x, jint y, jvm::JArray<jint> xOffsets, jvm::JArray<jint> yOffsets) {
    jint baseY = y - this->lineHeight;
    jint tagStart = -1;
    jint prevChar = 0;
    jint charIdx = 0;
    jint len = text->length();
    for (jint i = 0; i < len; i++) {
        jint ch = text->charAt(i);
        if (ch == 60) {
            tagStart = i;
        } else {
            jint xOff = 0;
            jint yOff = 0;
            jint iconIdx = 0;
            if (ch == 62 && tagStart != -1) {
                jvm::Ref<JagString> tag = text->substring(i, tagStart + 1);
                tagStart = -1;
                if (tag->strEquals(Font::TAG_LT)) {
                    ch = 60;
                } else if (tag->strEquals(Font::TAG_GT)) {
                    ch = 62;
                } else if (tag->strEquals(Font::TAG_NBSP)) {
                    ch = 160;
                } else if (tag->strEquals(Font::TAB_SHY)) {
                    ch = 173;
                } else if (tag->strEquals(Font::TAB_TIMES)) {
                    ch = 215;
                } else if (tag->strEquals(Font::TAB_EURO)) {
                    ch = 128;
                } else if (tag->strEquals(Font::TAB_COPY)) {
                    ch = 169;
                } else {
                    if (!tag->strEquals(Font::TAG_REG)) {
                        if (tag->startsWith(Font::TAG_IMG)) {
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
                                jvm::Ref<IndexedSprite> icon = this->nameIcons[iconIdx];
                                jint iconHeight = this->nameIconHeights == nullptr ? icon->innerHeight : this->nameIconHeights[iconIdx];
                                if (Font::alphaOverride == 256) {
                                    icon->renderTransparent(x + xOff, baseY + this->lineHeight - iconHeight + yOff);
                                } else {
                                    icon->renderAlpha(x + xOff, baseY + this->lineHeight - iconHeight + yOff, Font::alphaOverride);
                                }
                                x += icon->innerWidth;
                                prevChar = 0;
                            } catch (const jvm::Exception&) {
                            }
                        } else {
                            this->parseTag(tag);
                        }
                        continue;
                    }
                    ch = 174;
                }
            }
            if (tagStart == -1) {
                if (this->kerning != nullptr && prevChar != 0) {
                    x += this->kerning[(prevChar << 8) + ch];
                }
                jint glyphW = this->spriteInnerWidths[ch];
                xOff = this->spriteInnerHeights[ch];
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
                    if (Font::spaceWidth > 0) {
                        Font::extraSpaceWidth += Font::spaceWidth;
                        x += Font::extraSpaceWidth >> 8;
                        Font::extraSpaceWidth &= 0xFF;
                    }
                } else if (Font::alphaOverride == 256) {
                    if (Font::shadowColorOverride != -1) {
                        this->renderGlyph(ch, x + this->spriteXOffsets[ch] + yOff + 1, baseY + this->spriteYOffsets[ch] + 1 + iconIdx, glyphW, xOff, Font::shadowColorOverride);
                    }
                    this->renderGlyph(ch, x + this->spriteXOffsets[ch] + yOff, baseY + this->spriteYOffsets[ch] + iconIdx, glyphW, xOff, Font::colorOverride);
                } else {
                    if (Font::shadowColorOverride != -1) {
                        this->renderGlyphTransparent(ch, x + this->spriteXOffsets[ch] + yOff + 1, baseY + this->spriteYOffsets[ch] + 1 + iconIdx, glyphW, xOff, Font::shadowColorOverride, Font::alphaOverride);
                    }
                    this->renderGlyphTransparent(ch, x + this->spriteXOffsets[ch] + yOff, baseY + this->spriteYOffsets[ch] + iconIdx, glyphW, xOff, Font::colorOverride, Font::alphaOverride);
                }
                jint advanceW = this->glyphWidths[ch];
                if (Font::strikethroughColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + jvm::d2i(((jdouble)this->lineHeight * 0.7)), advanceW, Font::strikethroughColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + jvm::d2i(((jdouble)this->lineHeight * 0.7)), advanceW, Font::strikethroughColor);
                    }
                }
                if (Font::underlineColor != -1) {
                    if (GlRenderer::enabled) {
                        GlRaster::drawHorizontalLine(x, baseY + this->lineHeight, advanceW, Font::underlineColor);
                    } else {
                        SoftwareRaster::drawHorizontalLine(x, baseY + this->lineHeight, advanceW, Font::underlineColor);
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
