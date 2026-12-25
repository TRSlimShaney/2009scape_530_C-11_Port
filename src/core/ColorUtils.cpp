#include "core/ColorUtils.h"

#include <algorithm>

namespace rt4 {

int colors::rgbToHsl(int rgb) {
    const double r = (rgb >> 16 & 0xFF) / 256.0;
    const double g = (rgb >> 8 & 0xFF) / 256.0;
    const double b = (rgb & 0xFF) / 256.0;
    const double low = std::min(r, std::min(g, b));
    const double high = std::max(r, std::max(g, b));
    const double lightness = (low + high) / 2.0;
    double hue = 0.0;
    double saturation = 0.0;
    if (low != high) {
        saturation = lightness < 0.5 ? (high - low) / (low + high) : (high - low) / (2.0 - high - low);
        if (high == r) hue = (g - b) / (high - low);
        else if (high == g) hue = (b - r) / (high - low) + 2.0;
        else hue = (r - g) / (high - low) + 4.0;
    }
    return packHsl((int)(hue / 6.0 * 256.0), ints::clamp((int)(saturation * 256.0), 0, 255),
                   ints::clamp((int)(lightness * 256.0), 0, 255));
}

int colors::packHsl(int hue, int saturation, int lightness) {
    // near white there is less room for saturation
    if (lightness > 243) saturation >>= 4;
    else if (lightness > 217) saturation >>= 3;
    else if (lightness > 192) saturation >>= 2;
    else if (lightness > 179) saturation >>= 1;
    return ((hue >> 2) << 10) + ((saturation >> 5) << 7) + (lightness >> 1);
}

} // namespace rt4
