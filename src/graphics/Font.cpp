#include "graphics/Font.h"

#include "client/Client.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <string>

#include "cache/Js5.h"
#include "core/Arithmetic.h"
#include "core/Errors.h"
#include "graphics/GlFont.h"
#include "graphics/GlRenderer.h"
#include "graphics/Raster.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SpriteFile.h"

namespace rt4 {

namespace {

const int NO_BREAK_SPACE = 160;

bool readNumber(const Text& digits, int radix, int& number) {
    try {
        number = digits.toNumber(radix);
        return true;
    } catch (const Error&) {
        return false;
    }
}

} // namespace

FontMetrics::FontMetrics(const Array<int8_t>& data) {
    for (int i = 0; i < 256; i++) widths_[i] = data.at(i) & 0xFF;
    if (data.length() == 257) lineHeight = data.at(256) & 0xFF;
    else readKerning(data);
}

// The characters' heights and tops, and for each row of them how much empty space there is on the left
// and on the right. That tells how close two characters can come.
void FontMetrics::readKerning(const Array<int8_t>& data) {
    int at = 256;
    int heights[256], tops[256];
    for (int& height : heights) height = data.at(at++) & 0xFF;
    for (int& top : tops) top = data.at(at++) & 0xFF;
    std::vector<int8_t> leftSpace[256], rightSpace[256];
    for (std::vector<int8_t>* side : {leftSpace, rightSpace}) {
        for (int i = 0; i < 256; i++) {
            side[i].resize(heights[i]);
            int8_t space = 0;
            for (int8_t& row : side[i]) row = space = (int8_t)(space + data.at(at++));
        }
    }
    kerning_.resize(256 * 256);
    for (int left = 0; left < 256; left++) {
        for (int right = 0; right < 256; right++) {
            if (left == ' ' || left == NO_BREAK_SPACE || right == ' ' || right == NO_BREAK_SPACE) continue;
            int space = std::min(widths_[left], widths_[right]);
            const int bottom = std::min(tops[left] + heights[left], tops[right] + heights[right]);
            for (int y = std::max(tops[left], tops[right]); y < bottom; y++)
                space = std::min(space, rightSpace[left][y - tops[left]] + leftSpace[right][y - tops[right]]);
            kerning_[(left << 8) + right] = (int8_t)-space;
        }
    }
    lineHeight = tops[' '] + heights[' '];
}

Text FontMetrics::escape(const Text& text) {
    Text escaped = "";
    for (int i = 0; i < text.length(); i++) {
        const int character = text.charAt(i);
        if (character == '<') escaped += "<lt>";
        else if (character == '>') escaped += "<gt>";
        else escaped.append(character);
    }
    return escaped;
}

int FontMetrics::kerning(int previous, int character) const {
    return kerning_.empty() || previous == 0 ? 0 : kerning_[(previous << 8) + character];
}

int FontMetrics::advance(int previous, int character) const { return widths_[character] + kerning(previous, character); }

int FontMetrics::tagCharacter(const Text& tag) {
    static const struct {
        const char* tag;
        int character;
    } TAGS[] = {{"lt", '<'}, {"gt", '>'}, {"nbsp", NO_BREAK_SPACE}, {"shy", 173}, {"times", 215}, {"euro", 128}, {"copy", 169}, {"reg", 174}};
    for (const auto& known : TAGS)
        if (tag == known.tag) return known.character;
    return 0;
}

IndexedSprite* FontMetrics::nameIcon(const Text& tag) const {
    int icon;
    if (!tag.startsWith("img=") || nameIcons_.empty() || !readNumber(tag.substring(4), 10, icon)) return nullptr;
    return icon >= 0 && icon < nameIcons_.length() ? nameIcons_.at(icon).get() : nullptr;
}

int FontMetrics::getStringWidth(const Text& text) const {
    if (text == nullptr) return 0;
    int width = 0;
    int previous = 0;
    int tagStart = -1;
    for (int i = 0; i < text.length(); i++) {
        int character = text.charAt(i);
        if (character == '<') {
            tagStart = i;
            continue;
        }
        if (character == '>' && tagStart != -1) {
            const Text tag = text.substring(tagStart + 1, i);
            tagStart = -1;
            character = tagCharacter(tag);
            if (character == 0) {
                if (const IndexedSprite* icon = nameIcon(tag)) {
                    width += icon->innerWidth;
                    previous = 0;
                }
                continue;
            }
        }
        if (tagStart != -1) continue;
        width += advance(previous, character);
        previous = character;
    }
    return width;
}

std::vector<Text> FontMetrics::splitParagraph(const Text& text, int maxWidth) const {
    std::vector<Text> lines;
    if (text == nullptr) return lines;
    std::string written;  // text without what is not in a finished tag
    int lineStart = 0;
    int width = 0;  // of the line so far
    // Where the line can be broken: after its last space (which is then left out) or hyphen
    int breakAt = -1, breakWidth = 0, breakSpace = 0;
    int previous = 0;
    int tagStart = -1;
    for (int i = 0; i < text.length(); i++) {
        const int character = text.charAt(i);
        if (character == '<') {
            tagStart = i;
            continue;
        }
        if (character == '>' && tagStart != -1) {
            const Text tag = text.substring(tagStart + 1, i);
            tagStart = -1;
            written += '<' + tag.bytes() + '>';
            if (tag == "br") {
                lines.push_back(Text(written.substr(lineStart)));
                lineStart = (int)written.size();
                width = 0;
                breakAt = -1;
                previous = 0;
            } else if (const int meant = tagCharacter(tag)) {
                width += advance(previous, meant);
                previous = meant;
            } else if (const IndexedSprite* icon = nameIcon(tag)) {
                width += icon->innerWidth;
                previous = 0;
            }
        } else if (tagStart == -1) {
            written += (char)character;
            width += advance(previous, character);
            previous = character;
        } else {
            continue;
        }
        if (character == ' ') {
            breakAt = (int)written.size();
            breakWidth = width;
            breakSpace = 1;
        }
        if (width > maxWidth && breakAt >= 0) {
            lines.push_back(Text(written.substr(lineStart, breakAt - breakSpace - lineStart)));
            lineStart = breakAt;
            breakAt = -1;
            width -= breakWidth;
            previous = 0;
        }
        if (character == '-') {
            breakAt = (int)written.size();
            breakWidth = width;
            breakSpace = 0;
        }
    }
    if ((int)written.size() > lineStart) lines.push_back(Text(written.substr(lineStart)));
    return lines;
}

int FontMetrics::getMaxLineWidth(const Text& text, int maxWidth) const {
    int widest = 0;
    for (const Text& line : splitParagraph(text, maxWidth)) widest = std::max(widest, getStringWidth(line));
    return widest;
}

Font::Font(const Array<int8_t>& data, const SpriteFile& sprites) : FontMetrics(data) {
    if (sprites.frames.size() < 256) throw Error("Too few characters");
    int top = INT_MAX, bottom = INT_MIN;
    for (int i = 0; i < 256; i++) {
        const SpriteSize& sprite = sprites.frames[i];
        glyphs_[i].xOffset = sprite.xOffset;
        glyphs_[i].yOffset = sprite.yOffset;
        glyphs_[i].width = sprite.width;
        glyphs_[i].height = sprite.height;
        if (sprite.height != 0) top = std::min(top, sprite.yOffset);
        bottom = std::max(bottom, sprite.yOffset + sprite.height);
    }
    topPadding_ = lineHeight - top;
    bottomPadding_ = bottom - lineHeight;
}

Ref<Font> Font::load(Client& client, int id, Js5& sprites, Js5& metrics) {
    if (!client.gl.enabled) return SoftwareFont::load(id, sprites, metrics);
    const SpriteFile glyphs(sprites, id);
    if (!glyphs.isLoaded()) return nullptr;
    const Array<int8_t> data = metrics.fetchFile(id, 0);
    return data == nullptr ? Ref<Font>() : Ref<Font>(makeRef<GlFont>(client, data, glyphs));
}

Font::Style::Style(int color, int shadow, int alpha) : color(color), shadow(shadow), alpha(alpha) { reset(); }

void Font::Style::reset() {
    currentColor = color;
    currentShadow = shadow;
    currentAlpha = alpha;
    strikethrough = underline = -1;
    extraPerSpace = extraRest = 0;
}

void Font::Style::apply(const Text& tag) {
    if (tag.startsWith("col=")) readNumber(tag.substring(4), 16, currentColor);
    else if (tag == "/col") currentColor = color;
    else if (tag.startsWith("trans=")) readNumber(tag.substring(6), 10, currentAlpha);
    else if (tag == "/trans") currentAlpha = alpha;
    else if (tag.startsWith("str=")) readNumber(tag.substring(4), 16, strikethrough);
    else if (tag == "str") strikethrough = 0x800000;
    else if (tag == "/str") strikethrough = -1;
    else if (tag.startsWith("u=")) readNumber(tag.substring(2), 16, underline);
    else if (tag == "u") underline = 0;
    else if (tag == "/u") underline = -1;
    else if (tag.startsWith("shad=")) readNumber(tag.substring(5), 16, currentShadow);
    else if (tag == "shad") currentShadow = 0;
    else if (tag == "/shad") currentShadow = shadow;
    else if (tag == "br") reset();
}

void Font::render(Client& client, const Text& text, int x, int y, Style& style, const Offsets& xOffsets, const Offsets& yOffsets) {
    const int top = y - lineHeight;
    const bool moved = !xOffsets.empty() || !yOffsets.empty();
    int count = 0;  // of the characters and icons so far
    int previous = 0;
    int tagStart = -1;
    for (int i = 0; i < text.length(); i++) {
        int character = text.charAt(i);
        if (character == '<') {
            tagStart = i;
            continue;
        }
        Text tag;
        if (character == '>' && tagStart != -1) {
            tag = text.substring(tagStart + 1, i);
            tagStart = -1;
            character = tagCharacter(tag);
            if (character == 0 && !tag.startsWith("img=")) {
                style.apply(tag);
                continue;
            }
        }
        if (tagStart != -1) continue;

        const int dx = xOffsets.empty() ? 0 : xOffsets[count];
        const int dy = yOffsets.empty() ? 0 : yOffsets[count];
        count++;
        if (character == 0) {
            if (IndexedSprite* icon = nameIcon(tag)) {
                if (style.currentAlpha == 256) icon->renderTransparent(client, x + dx, y - icon->innerHeight + dy);
                else icon->renderAlpha(client, x + dx, y - icon->innerHeight + dy, style.currentAlpha);
                x += icon->innerWidth;
                previous = 0;
            }
            continue;
        }
        x += kerning(previous, character);
        if (character != ' ') {
            const int glyphX = x + glyphs_[character].xOffset + dx, glyphY = top + glyphs_[character].yOffset + dy;
            if (style.currentShadow != -1) drawGlyph(client, character, glyphX + 1, glyphY + 1, style.currentShadow, style.currentAlpha);
            drawGlyph(client, character, glyphX, glyphY, style.currentColor, style.currentAlpha);
        } else if (style.extraPerSpace > 0) {
            style.extraRest += style.extraPerSpace;
            x += style.extraRest >> 8;
            style.extraRest &= 0xFF;
        }
        const int width = widths_[character];
        if (style.strikethrough != -1) Raster::drawHorizontalLine(client, x, top + truncToInt((double)lineHeight * 0.7), width, style.strikethrough);
        if (style.underline != -1) Raster::drawHorizontalLine(client, x, moved ? y : y + 1, width, style.underline);
        x += width;
        previous = character;
    }
}

void Font::renderLeft(Client& client, const Text& text, int x, int y, int color, int shadow) {
    if (text == nullptr) return;
    Style style(color, shadow);
    render(client, text, x, y, style);
}

void Font::renderCenter(Client& client, const Text& text, int x, int y, int color, int shadow) {
    renderLeft(client, text, x - getStringWidth(text) / 2, y, color, shadow);
}

void Font::renderRight(Client& client, const Text& text, int x, int y, int color, int shadow) {
    renderLeft(client, text, x - getStringWidth(text), y, color, shadow);
}

// Has the line's spaces take up what it is short of width.
void Font::justify(const Text& line, int width, Style& style) const {
    int spaces = 0;
    bool inTag = false;
    for (int i = 0; i < line.length(); i++) {
        const int character = line.charAt(i);
        if (character == '<') inTag = true;
        else if (character == '>') inTag = false;
        else if (!inTag && character == ' ') spaces++;
    }
    if (spaces > 0) style.extraPerSpace = divide((width - getStringWidth(line)) << 8, spaces);
}

void Font::renderParagraph(Client& client, const Text& text, int x, int y, int width, int height, int color, int shadow, int halign, int valign, int lineSpacing) {
    if (text == nullptr) return;
    Style style(color, shadow);
    if (lineSpacing == 0) lineSpacing = lineHeight;
    const bool oneLine = height < topPadding_ + bottomPadding_ + lineSpacing && height < lineSpacing * 2;
    const std::vector<Text> lines = splitParagraph(text, oneLine ? (int)NO_LIMIT : width);
    const int count = (int)lines.size();
    const int spare = height - topPadding_ - bottomPadding_ - (count - 1) * lineSpacing;
    if (valign == 3 && count == 1) valign = 1;
    y += topPadding_;
    if (valign == 1) {
        y += spare / 2;
    } else if (valign == 2) {
        y += spare;
    } else if (valign != 0) {
        const int gap = std::max(0, divide(spare, count + 1));
        y += gap;
        lineSpacing += gap;
    }
    for (int i = 0; i < count; i++, y += lineSpacing) {
        const Text& line = lines[i];
        if (halign == 1) {
            render(client, line, x + (width - getStringWidth(line)) / 2, y, style);
        } else if (halign == 2) {
            render(client, line, x + width - getStringWidth(line), y, style);
        } else if (halign == 0 || i == count - 1) {
            render(client, line, x, y, style);
        } else {
            justify(line, width, style);
            render(client, line, x, y, style);
            style.extraPerSpace = 0;
        }
    }
}

void Font::renderMoved(Client& client, const Text& text, int x, int y, int color, const Offsets& xOffsets, const Offsets& yOffsets) {
    Style style(color, 0);
    render(client, text, x - getStringWidth(text) / 2, y, style, xOffsets, yOffsets);
}

void Font::renderWave(Client& client, const Text& text, int x, int y, int color, int tick) {
    if (text == nullptr) return;
    Offsets yOffsets(text.length());
    for (int i = 0; i < text.length(); i++) yOffsets[i] = truncToInt(std::sin((double)i / 2.0 + (double)tick / 5.0) * 5.0);
    renderMoved(client, text, x, y, color, Offsets(), yOffsets);
}

void Font::renderWave2(Client& client, const Text& text, int x, int y, int color, int tick) {
    if (text == nullptr) return;
    Offsets xOffsets(text.length()), yOffsets(text.length());
    for (int i = 0; i < text.length(); i++) {
        xOffsets[i] = truncToInt(std::sin((double)i / 5.0 + (double)tick / 5.0) * 5.0);
        yOffsets[i] = truncToInt(std::sin((double)i / 3.0 + (double)tick / 5.0) * 5.0);
    }
    renderMoved(client, text, x, y, color, xOffsets, yOffsets);
}

void Font::renderShake(Client& client, const Text& text, int x, int y, int color, int tick, int age) {
    if (text == nullptr) return;
    const double height = std::max(0.0, 7.0 - (double)age / 8.0);
    Offsets yOffsets(text.length());
    for (int i = 0; i < text.length(); i++) yOffsets[i] = truncToInt(std::sin((double)i / 1.5 + (double)tick) * height);
    renderMoved(client, text, x, y, color, Offsets(), yOffsets);
}

namespace {

// Random gaps between count characters; returns how many
int randomGaps(int count, Random& random, std::vector<int>& xOffsets) {
    int gaps = 0;
    for (int i = 0; i < count; i++) {
        xOffsets.push_back(gaps);
        if ((random.nextInt() & 0x3) == 0) gaps++;
    }
    return gaps;
}

} // namespace

int Font::renderIrregular(Client& client, const Text& text, int x, int y, Random& random, int seed) {
    if (text == nullptr) return 0;
    random.setSeed(seed);
    Style style(0xFFFFFF, 0, (random.nextInt() & 0x1F) + 192);
    Offsets xOffsets;
    const int gaps = randomGaps(text.length(), random, xOffsets);
    render(client, text, x, y, style, xOffsets);
    return gaps;
}

int Font::renderIrregular(Client& client, const Text& text, int x, int y, int width, int height, int color, int shadow, int halign, int valign, Random& random, int seed, ArrayView<int> bounds) {
    if (text == nullptr) return 0;
    random.setSeed(seed);
    Style style(color, shadow, (random.nextInt() & 0x1F) + 192);
    Offsets xOffsets;
    const int gaps = randomGaps(text.length(), random, xOffsets);
    const int textWidth = getStringWidth(text) + gaps;
    if (halign == 1) x += (width - textWidth) / 2;
    if (halign == 2) x += width - textWidth;
    if (valign == 1) y += (height - topPadding_ - bottomPadding_) / 2;
    if (valign == 2) y += height - topPadding_ - bottomPadding_;
    render(client, text, x, y + topPadding_, style, xOffsets);
    if (!bounds.empty()) {
        bounds[0] = x;
        bounds[1] = y;
        bounds[2] = textWidth;
        bounds[3] = topPadding_ + bottomPadding_;
    }
    return gaps;
}

} // namespace rt4
