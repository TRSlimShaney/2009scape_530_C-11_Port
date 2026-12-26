#include "core/RandomUtils.h"

#include <cstdint>

#include "core/Errors.h"
#include "core/IntUtils.h"

namespace rt4 {

int nextTextureInt(Random& random, int bound) {
    if (bound <= 0) throw ArgumentError("bound must be positive");
    if (ints::isPowerOf2(bound)) return (int)(((int64_t)(uint32_t)random.nextInt() * bound) >> 32);
    // Past the last whole multiple of the bound, the low numbers would come up more often.
    const int64_t end = INT64_C(0x80000000) - INT64_C(0x100000000) % bound;
    int sample;
    do {
        sample = random.nextInt();
    } while (sample >= end);
    const int remainder = sample % bound;
    return remainder < 0 ? remainder + bound : remainder;
}

} // namespace rt4
