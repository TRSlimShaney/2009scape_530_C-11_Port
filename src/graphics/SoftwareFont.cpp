#include "graphics/SoftwareFont.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "core/Array.h"
#include "graphics/SoftwareBlit.h"
#include "graphics/SpriteFile.h"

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

void SoftwareFont::drawGlyph(int character, int x, int y, int color, int alpha) {
    const Glyph& glyph = glyphs_[character];
    const int8_t* const pixels = pixels_[character].data();
    if (alpha != 256) {
        const int part = blit::scale(color, alpha), rest = 256 - alpha;
        blit::copy(pixels, glyph.width, glyph.height, x, y, [part, rest](int& target, int8_t pixel) {
            if (pixel != 0) target = blit::scale(target, rest) + part;
        });
        return;
    }
    const auto put = [color](int& target, int8_t pixel) {
        if (pixel != 0) target = color;
    };
    if (theClient().raster.lineMaskStarts.empty()) blit::copy(pixels, glyph.width, glyph.height, x, y, put);
    else blit::copyMasked(pixels, glyph.width, glyph.height, x, y, theClient().raster.lineMaskStarts, theClient().raster.lineMaskWidths, put);
}

} // namespace rt4
