// TrueType text for the AWT emulation (java.awt.Font/FontMetrics/Graphics.drawString).
#ifndef RT4_PLATFORM_TEXT_H
#define RT4_PLATFORM_TEXT_H

#include <cstdint>
#include <string>
#include <vector>

namespace platform {

// Font metrics and rendering for a logical font (name, style bits as java.awt.Font, size in px).
// Strings are UTF-8. All results are 0 / empty when no system font could be loaded.
int textWidth(const std::string& name, int style, int size, const std::string& s);
int textAscent(const std::string& name, int style, int size);
int textDescent(const std::string& name, int style, int size);

// Rasterises s with its baseline at y = baseline (in the mask) and its origin at x = 0: mask is
// width * height coverage values (0..255); baseline is the row of the baseline.
bool renderText(const std::string& name, int style, int size, const std::string& s,
                std::vector<uint8_t>& mask, int& width, int& height, int& baseline);

} // namespace platform

#endif
