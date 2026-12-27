#ifndef RT4_WORLDMAPFONT_H
#define RT4_WORLDMAPFONT_H

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "core/Text.h"

namespace rt4 {

class Client;

// Letters of the system's font, for the world map's labels
class WorldMapFont {
public:
    struct Glyph {
        int left, top;  // from the pen to its corner; top is upwards from the line it stands on
        int width, height;
        int advance;
        std::vector<uint8_t> pixels;  // 1 where it is
    };

    static const std::string ALPHABET;  // Latin-1

    std::vector<Glyph> glyphs;  // of the alphabet

    explicit WorldMapFont(int size);

    static int glyphOf(int character);  // which one, the = for those there aren't
    int lineHeight() const { return lineHeight_; }
    int ascent() const { return glyphs[0].top; }  // of capitals
    int widthOf(const Text& text) const;
    void drawCentered(Client& client, const Text& text, int x, int y, int color) const;  // y: the line it stands on. With a shadow.

private:
    int lineHeight_;

    static void drawGlyph(Client& client, const Glyph& glyph, int x, int y, int color);
};

// In all the sizes for the labels at the map's zooms
class WorldMapFonts {
public:
    static const int COUNT = 8;

    void load(int index);  // one at a time: it takes a while
    bool isLoaded(int index) const { return fonts_[index] != nullptr; }
    const WorldMapFont* find(int labelSize, float zoom) const;  // null at zooms that no labels are drawn at

private:
    std::array<std::unique_ptr<WorldMapFont>, COUNT> fonts_;
};

} // namespace rt4

#endif
