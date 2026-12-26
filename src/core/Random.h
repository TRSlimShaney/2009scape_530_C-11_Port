#ifndef RT4_CORE_RANDOM_H
#define RT4_CORE_RANDOM_H

#include <cstdint>

#include "core/Errors.h"
#include "core/Object.h"

namespace rt4 {

// Random numbers from a 48-bit linear congruential generator. Textures and terrain are made from
// its numbers for given seeds, so the sequence must stay as it is.
class Random : public Object {
public:
    Random();  // another seed each time
    explicit Random(int64_t seed) { setSeed(seed); }

    void setSeed(int64_t seed) { state_ = ((uint64_t)seed ^ MULTIPLIER) & MASK; }

    int nextInt() { return next(32); }
    int nextInt(int bound) {
        if (bound <= 0) throw ArgumentError("bound must be positive");
        int bits = next(31);
        if ((bound & (bound - 1)) == 0) return (int)(((int64_t)bound * bits) >> 31);
        // Past the last whole multiple of the bound, the low numbers would come up more often.
        while ((int64_t)bits - bits % bound + (bound - 1) > INT32_MAX) bits = next(31);
        return bits % bound;
    }
    int64_t nextLong() {
        const uint64_t high = (uint64_t)(int64_t)next(32) << 32;
        return (int64_t)(high + (uint64_t)(int64_t)next(32));
    }
    bool nextBoolean() { return next(1) != 0; }
    float nextFloat() { return (float)next(24) / (float)(1 << 24); }
    double nextDouble() {
        const int64_t high = (int64_t)next(26) << 27;
        return (double)(high + next(27)) / (double)(INT64_C(1) << 53);
    }

private:
    static const uint64_t MULTIPLIER = 0x5DEECE66DULL;
    static const uint64_t MASK = (1ULL << 48) - 1;

    int next(int bits) {
        state_ = (state_ * MULTIPLIER + 11) & MASK;
        return (int)(uint32_t)(state_ >> (48 - bits));
    }

    uint64_t state_;
};

// From 0 up to 1, of a generator that all threads share. The tests seed it.
double randomDouble();
void seedRandomDouble(int64_t seed);

} // namespace rt4

#endif
