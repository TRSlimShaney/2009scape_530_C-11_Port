#include "ui/WorldMapFont.h"

#include "client/Client.h"
#include <algorithm>

#include "graphics/SoftwareRaster.h"
#include "platform/Text.h"

namespace rt4 {

namespace {

const char* const FACE = "Helvetica";
const int BOLD = 1;

std::string utf8Of(uint8_t c) {
    if (c < 0x80) return std::string(1, (char)c);
    return std::string{(char)(0xC0 | c >> 6), (char)(0x80 | (c & 0x3F))};
}

WorldMapFont::Glyph makeGlyph(int size, uint8_t character) {
    const std::string text = utf8Of(character);
    const int ascent = platform::textAscent(FACE, BOLD, size);
    // The part of the letter that is within the font's lines, and then that without what is empty around it
    const int width = platform::textWidth(FACE, BOLD, size, text), height = ascent + platform::textDescent(FACE, BOLD, size);
    std::vector<uint8_t> pixels(width * height), mask;
    int maskWidth, maskHeight, baseline;
    int left = width, top = height, right = 0, bottom = 0;
    if (platform::renderText(FACE, BOLD, size, text, mask, maskWidth, maskHeight, baseline)) {
        for (int row = 0; row < maskHeight; row++) {
            const int y = row + ascent - baseline;
            for (int x = 0; x < std::min(maskWidth, width) && y >= 0 && y < height; x++) {
                if (mask[row * maskWidth + x] < 128) continue;
                pixels[y * width + x] = 1;
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x + 1);
                bottom = std::max(bottom, y + 1);
            }
        }
    }
    if (right == 0) {  // a space
        left = top = 0;
        right = width;
        bottom = height;
    }
    WorldMapFont::Glyph glyph;
    glyph.left = left;
    glyph.top = ascent - top;
    glyph.width = right - left;
    glyph.height = bottom - top;
    glyph.advance = width;
    for (int y = top; y < bottom; y++) glyph.pixels.insert(glyph.pixels.end(), pixels.begin() + y * width + left, pixels.begin() + y * width + right);
    return glyph;
}

} // namespace

const std::string WorldMapFont::ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!\"\243$%^&*()-_=+[{]};:'@#~,<.>/\077\\| \304\313\317\326\334\344\353\357\366\374\377\337\301\300\311\310\315\314\323\322\332\331\341\340\351\350\355\354\363\362\372\371\302\312\316\324\333\342\352\356\364\373\306\346";

WorldMapFont::WorldMapFont(int size)
    : lineHeight_(platform::textAscent(FACE, BOLD, size) + platform::textDescent(FACE, BOLD, size) + platform::textLeading(FACE, BOLD, size) - 1) {
    for (char c : ALPHABET) glyphs.push_back(makeGlyph(size, (uint8_t)c));
}

int WorldMapFont::glyphOf(int character) {
    const size_t at = ALPHABET.find((char)character);
    return (int)(at == std::string::npos ? ALPHABET.find('=') : at);
}

int WorldMapFont::widthOf(const Text& text) const {
    int width = 0;
    for (int i = 0; i < text.length(); i++) width += glyphs[glyphOf(text.charAt(i))].advance;
    return width;
}

void WorldMapFont::drawCentered(Client& client, const Text& text, int x, int y, int color) const {
    const int half = widthOf(text) / 2;
    if (x - half > client.raster.clipRight || x + half < client.raster.clipLeft || y - ascent() > client.raster.clipBottom || y < 0) return;
    x -= half;
    for (int i = 0; i < text.length(); i++) {
        const Glyph& glyph = glyphs[glyphOf(text.charAt(i))];
        if (color != 0) {
            drawGlyph(client, glyph, x + 1, y, 1);
            drawGlyph(client, glyph, x, y + 1, 1);
        }
        drawGlyph(client, glyph, x, y, color);
        x += glyph.advance;
    }
}

void WorldMapFont::drawGlyph(Client& client, const Glyph& glyph, int x, int y, int color) {
    x += glyph.left;
    y -= glyph.top;
    // (it leaves out the last row and column of the area too)
    const int left = std::max(x, client.raster.clipLeft), right = std::min(x + glyph.width, client.raster.clipRight - 1);
    const int top = std::max(y, client.raster.clipTop), bottom = std::min(y + glyph.height, client.raster.clipBottom - 1);
    for (int row = top; row < bottom; row++) {
        for (int column = left; column < right; column++) {
            if (glyph.pixels[(row - y) * glyph.width + column - x]) client.raster.pixels[row * client.raster.width + column] = color;
        }
    }
}

void WorldMapFonts::load(int index) {
    static const int SIZES[COUNT] = {11, 12, 14, 17, 19, 22, 26, 30};
    fonts_[index].reset(new WorldMapFont(SIZES[index]));
}

const WorldMapFont* WorldMapFonts::find(int labelSize, float zoom) const {
    const int level = zoom == 3 ? 0 : zoom == 4 ? 1 : zoom == 6 ? 2 : zoom >= 8 ? 3 : -1;
    return level == -1 || labelSize > 2 ? nullptr : fonts_[labelSize * 2 + level].get();
}

} // namespace rt4
