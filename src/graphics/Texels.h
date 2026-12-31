// Not in the original: the pixels of a texture for the software renderer. As the game draws them each has its color. As
// MediaFiles has them, for a console, each has a place among up to 256 colors, which a PlayStation 2's graphics chip can
// take as they are.
#ifndef RT4_TEXELS_H
#define RT4_TEXELS_H

#include <cstdint>

#include "core/Array.h"

namespace rt4 {

struct Texels {
    Array<int> colors;     // 0xRRGGBB, of the pixels or of the places
    Array<int8_t> places;  // null if colors has the pixels themselves

    Texels() {}
    Texels(std::nullptr_t) {}
    Texels(const Array<int>& pixels) : colors(pixels) {}
    Texels(const Array<int>& colors, const Array<int8_t>& places) : colors(colors), places(places) {}

    // The best places for these pixels. With more than 256 colors those that are nearly alike become one. 0, which is
    // see-through, stays 0, and nothing else becomes it.
    static Texels ofPixels(const Array<int>& pixels);
    static int countColors(const Array<int>& pixels);

    int length() const { return places ? places.length() : colors.length(); }
    int operator[](int i) const { return places ? colors[(uint8_t)places[i]] : colors[i]; }
    bool isSame(const Texels& other) const { return colors == other.colors && places == other.places; }
    explicit operator bool() const { return (bool)colors; }
    bool operator==(std::nullptr_t) const { return !colors; }
    bool operator!=(std::nullptr_t) const { return (bool)colors; }
};

} // namespace rt4

#endif
