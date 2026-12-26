#include "graphics/SoftwareFont.h"

#include "cache/Js5.h"
#include "graphics/SoftwareBlit.h"
#include "graphics/SpriteFile.h"

namespace rt4 {

namespace {

// color times alpha, in 256ths
int scale(int color, int alpha) {
    return ((((color & 0xFF00FF) * alpha) & (int)0xFF00FF00) + (((color & 0xFF00) * alpha) & 0xFF0000)) >> 8;
}

} // namespace

Ref<SoftwareFont> SoftwareFont::load(int id, const Ref<Js5>& sprites, const Ref<Js5>& metrics) {
    const SpriteFile glyphs(sprites, id);
    if (!glyphs.isLoaded()) return nullptr;
    const Array<int8_t> data = metrics->fetchFile(id, 0);
    return data == nullptr ? Ref<SoftwareFont>() : makeRef<SoftwareFont>(data, glyphs);
}

SoftwareFont::SoftwareFont(const Array<int8_t>& data, const SpriteFile& sprites) : Font(data, sprites) {
    for (int i = 0; i < 256; i++) pixels_[i] = sprites.frames[i].pixels;
}

void SoftwareFont::drawGlyph(int character, int x, int y, int color, int alpha) {
    const Glyph& glyph = glyphs_[character];
    const int8_t* const pixels = pixels_[character].data();
    if (alpha != 256) {
        const int part = scale(color, alpha), rest = 256 - alpha;
        blit::copy(pixels, glyph.width, glyph.height, x, y, [part, rest](int& target, int8_t pixel) {
            if (pixel != 0) target = scale(target, rest) + part;
        });
        return;
    }
    const auto put = [color](int& target, int8_t pixel) {
        if (pixel != 0) target = color;
    };
    if (SoftwareRaster::lineMaskStarts == nullptr) blit::copy(pixels, glyph.width, glyph.height, x, y, put);
    else blit::copyMasked(pixels, glyph.width, glyph.height, x, y, SoftwareRaster::lineMaskStarts, SoftwareRaster::lineMaskWidths, put);
}

} // namespace rt4
