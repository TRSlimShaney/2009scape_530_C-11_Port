#ifndef RT4_NOISEVOLUMES_H
#define RT4_NOISEVOLUMES_H

#include <cstdint>

#include "core/Array.h"

namespace rt4 {

// Noise that changes with time as well: 64 pictures of 64 by 64 that follow each other smoothly, all
// repeating at their edges. Two bytes (luminance and alpha) for each pixel.
struct NoiseVolumes {
    static const int SIZE = 64;
    static Array<int8_t> makeRidges();   // for light on what is under water
    static Array<int8_t> makeStreaks();  // for waterfalls
};

} // namespace rt4

#endif
