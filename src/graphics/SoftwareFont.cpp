#include "graphics/SoftwareFont.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "core/Array.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareBlit.h"
#include "graphics/SpriteFile.h"
#include "graphics/SpritePainting.h"

namespace rt4 {

Ref<SoftwareFont> SoftwareFont::load(int id, Js5& sprites, Js5& metrics) {
    const SpriteFile glyphs(sprites, id);
    if (!glyphs.isLoaded()) return nullptr;
    const Array<int8_t> data = metrics.fetchFile(id, 0);
    return data == nullptr ? Ref<SoftwareFont>() : makeRef<SoftwareFont>(data, glyphs);
}

SoftwareFont::SoftwareFont(const Array<int8_t>& data, const SpriteFile& sprites) : Font(data, sprites) {
    for (int i = 0; i < 256; i++) pixels_[i] = sprites.frames[i].pixels;
}

void SoftwareFont::drawGlyph(Client& client, int character, int x, int y, int color, int alpha) {
    const Glyph& glyph = glyphs_[character];
    const int8_t* const pixels = pixels_[character].data();
    if (ChipPainter* const chip = client.raster.chip()) {
        if (glyph.width <= 0 || glyph.height <= 0) return;
        const painting::Source source = {ids_[character].get(), painting::Source::MASK, glyph.width, glyph.height, pixels, nullptr, false};
        if (client.raster.lineMaskStarts.empty() || alpha != 256) painting::draw(client, source, x, y, alpha, color);
        else chip->drawMasked(painting::clipOf(client), source, x, y, client.raster.lineMaskStarts, client.raster.lineMaskWidths, color);
        return;
    }
    if (alpha != 256) {
        const int part = blit::scale(color, alpha), rest = 256 - alpha;
        blit::copy(client, pixels, glyph.width, glyph.height, x, y, [part, rest](int& target, int8_t pixel) {
            if (pixel != 0) target = blit::scale(target, rest) + part;
        });
        return;
    }
    const auto put = [color](int& target, int8_t pixel) {
        if (pixel != 0) target = color;
    };
    if (client.raster.lineMaskStarts.empty()) blit::copy(client, pixels, glyph.width, glyph.height, x, y, put);
    else blit::copyMasked(client, pixels, glyph.width, glyph.height, x, y, client.raster.lineMaskStarts, client.raster.lineMaskWidths, put);
}

int SoftwareFont::doubledWidth(const Text& text) const {
    int width = 0;
    for (int i = 0; i < text.length(); i++) width += 2 * advance(i == 0 ? 0 : text.charAt(i - 1), text.charAt(i));
    return width;
}

void SoftwareFont::renderDoubled(Client& client, const Text& text, int x, int y, int color) const {
    for (int i = 0; i < text.length(); i++) {
        const int character = text.charAt(i), previous = i == 0 ? 0 : text.charAt(i - 1);
        const Glyph& glyph = glyphs_[character];
        const int left = x + 2 * (kerning(previous, character) + glyph.xOffset), top = y + 2 * (glyph.yOffset - lineHeight);
        const int8_t* pixel = pixels_[character].data();
        for (int row = 0; row < glyph.height; row++) {
            int start = 0;  // of those side by side
            for (int column = 0; column <= glyph.width; column++) {
                if (column < glyph.width && pixel[column] != 0) continue;
                if (column > start) Raster::fillRect(client, left + 2 * start, top + 2 * row, 2 * (column - start), 2, color);
                start = column + 1;
            }
            pixel += glyph.width;
        }
        x += 2 * advance(previous, character);
    }
}

} // namespace rt4
