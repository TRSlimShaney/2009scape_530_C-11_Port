#ifndef RT4_CORE_ARITHMETIC_H
#define RT4_CORE_ARITHMETIC_H

#include <cstdint>
#include <cstring>

#include "jvm/Exceptions.h"

namespace rt4 {

// Arithmetic with a result for every input, for where the game's data can bring anything along.
// What C++ leaves undefined is as the original game had it.

// Shifts go by the lowest five bits of the count (six for 64 bits).
inline int shl(int value, int count) { return (int)((uint32_t)value << (count & 31)); }
inline int shr(int value, int count) { return value >> (count & 31); }
inline int ushr(int value, int count) { return (int)((uint32_t)value >> (count & 31)); }  // zeros come in
inline int64_t ushr64(int64_t value, int count) { return (int64_t)((uint64_t)value >> (count & 63)); }

// Division throws when it is by zero, and wraps for the one quotient that doesn't fit.
inline int divide(int a, int b) {
    if (b == 0) throw jvm::ArithmeticException("/ by zero");
    return b == -1 ? (int)(0u - (uint32_t)a) : a / b;
}
inline int modulo(int a, int b) {  // with a's sign
    if (b == 0) throw jvm::ArithmeticException("/ by zero");
    return b == -1 ? 0 : a % b;
}
inline int64_t divide64(int64_t a, int64_t b) {
    if (b == 0) throw jvm::ArithmeticException("/ by zero");
    return b == -1 ? (int64_t)(0u - (uint64_t)a) : a / b;
}

// Towards zero; what doesn't fit becomes the nearest int, and NaN 0.
inline int truncToInt(double value) {
    if (value != value) return 0;
    if (value >= 2147483647.0) return INT32_MAX;
    if (value <= -2147483648.0) return INT32_MIN;
    return (int)value;
}

inline int bitsOf(float value) {
    int bits;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}
inline int64_t bitsOf(double value) {
    int64_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}

} // namespace rt4

#endif
