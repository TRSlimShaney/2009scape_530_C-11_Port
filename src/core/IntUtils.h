#ifndef RT4_INTUTILS_H
#define RT4_INTUTILS_H

#include <algorithm>
#include <cstdint>

namespace rt4 {
namespace ints {

inline int clamp(int value, int low, int high) { return value < low ? low : value > high ? high : value; }

inline bool isPowerOf2(int value) { return ((uint32_t)value & ((uint32_t)value - 1)) == 0; }

inline int roundUpToPowerOf2(int value) {
    if (value <= 0) return 0;
    uint32_t power = 1;
    while (power < (uint32_t)value) power <<= 1;
    return (int)power;
}

// How many bits it takes to write the value down.
inline int bitLength(int value) {
    int length = 0;
    for (uint32_t rest = (uint32_t)value; rest != 0; rest >>= 1) length++;
    return length;
}

// The lowest bits of the value in the opposite order.
inline int reverseBits(int value, int bits) {
    int reversed = 0;
    for (int i = 0; i < bits; i++) reversed = reversed << 1 | (value >> i & 1);
    return reversed;
}

inline int power(int base, int exponent) {
    uint32_t result = 1;
    for (int i = 0; i < exponent; i++) result *= (uint32_t)base;
    return (int)result;
}

} // namespace ints
} // namespace rt4

#endif
