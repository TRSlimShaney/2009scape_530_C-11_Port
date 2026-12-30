// Text in the fonts of the system: for the bar while the client starts, and the port's own menus.
#ifndef RT4_PLATFORM_TEXT_H
#define RT4_PLATFORM_TEXT_H

#include <cstdint>
#include <string>
#include <vector>

namespace platform {

// Font metrics and rendering for a logical font (name, style: 1 is bold, 2 italic, 3 both, size in px).
// Strings are UTF-8. All results are 0 / empty when no system font could be loaded.
int textWidth(const std::string& name, int style, int size, const std::string& s);
int textAscent(const std::string& name, int style, int size);
int textDescent(const std::string& name, int style, int size);
int textLeading(const std::string& name, int style, int size);

// Rasterises s with its baseline at y = baseline (in the mask) and its origin at x = 0: mask is
// width * height coverage values (0..255); baseline is the row of the baseline. On Windows the
// glyphs are GDI's, hinted and without antialiasing, so the values are 0 and 255; a caller drawing
// aliased text sets the pixels of 128 and up.
bool renderText(const std::string& name, int style, int size, const std::string& s,
                std::vector<uint8_t>& mask, int& width, int& height, int& baseline);

// Gives back the fonts' files, about 1 MB each, until they are needed again. What was drawn with them stays.
void forgetFonts();

} // namespace platform

#endif
