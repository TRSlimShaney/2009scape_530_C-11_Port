#ifndef RT4_COLORUTILS_H
#define RT4_COLORUTILS_H

#include "core/IntUtils.h"

namespace rt4 {

// The game keeps most colours as hue (6 bits), saturation (3) and lightness (7), and looks their RGB
// up in Rasteriser::palette. Light goes from 0 to 128, which leaves the colour as it is.
namespace colors {

enum : int { NO_COLOR = 12345678 };  // a tile without one

int rgbToHsl(int rgb);
int packHsl(int hue, int saturation, int lightness);  // each from 0 to 255

inline int clampLightness(int lightness) { return ints::clamp(lightness, 2, 126); }
inline int shade(int hsl, int light) { return (hsl & 0xFF80) + clampLightness(((hsl & 0x7F) * light) >> 7); }

// Of a floor's lower and upper layer: -1 is no colour below, but grey on top, where -2 is none.
inline int shadeUnderlay(int hsl, int light) { return hsl == -1 ? NO_COLOR : shade(hsl, light); }
inline int shadeOverlay(int hsl, int light) {
    return hsl == -2 ? NO_COLOR : hsl == -1 ? clampLightness(light) : shade(hsl, light);
}

} // namespace colors
} // namespace rt4

#endif
