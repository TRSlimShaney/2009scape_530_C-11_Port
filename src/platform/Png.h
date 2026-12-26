#ifndef RT4_PLATFORM_PNG_H
#define RT4_PLATFORM_PNG_H

#include <cstdint>
#include <string>

namespace platform {

// Writes a picture of 0x00RRGGBB pixels, not compressed. False if the file can't be made.
bool writePng(const std::string& path, const uint32_t* pixels, int width, int height);

} // namespace platform

#endif
