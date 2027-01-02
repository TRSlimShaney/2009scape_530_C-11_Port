#ifndef RT4_CORE_ARITHMETIC_H
#define RT4_CORE_ARITHMETIC_H

#include <cmath>
#include <cstdint>
#include <cstring>

#include "core/Errors.h"


namespace rt4 {

// Arithmetic with a result for every input, for where the game's data can bring anything along.
// What C++ leaves undefined is as the original game had it.

// A whole number that wraps around where an int may not overflow: for hashes and noise, for colors calculated
// two at a time, and for positions so far off the picture that they no longer matter. With an int it gives
// another one of these, and it can be used as an int.
class Wrapping {
public:
    Wrapping() : bits_(0) {}
    Wrapping(int value) : bits_((uint32_t)value) {}
    operator int() const { return (int)bits_; }

    Wrapping& operator+=(Wrapping b) { bits_ += b.bits_; return *this; }
    Wrapping& operator-=(Wrapping b) { bits_ -= b.bits_; return *this; }
    Wrapping& operator*=(Wrapping b) { bits_ *= b.bits_; return *this; }
    Wrapping operator-() const { return fromBits(0u - bits_); }
    Wrapping operator<<(int count) const { return fromBits(bits_ << (count & 31)); }
    Wrapping operator>>(int count) const { return (int)bits_ >> (count & 31); }  // keeps the sign

    friend Wrapping operator+(Wrapping a, Wrapping b) { return a += b; }
    friend Wrapping operator+(Wrapping a, int b) { return a += b; }
    friend Wrapping operator+(int a, Wrapping b) { return b += a; }
    friend Wrapping operator-(Wrapping a, Wrapping b) { return a -= b; }
    friend Wrapping operator-(Wrapping a, int b) { return a -= b; }
    friend Wrapping operator-(int a, Wrapping b) { return Wrapping(a) -= b; }
    friend Wrapping operator*(Wrapping a, Wrapping b) { return a *= b; }
    friend Wrapping operator*(Wrapping a, int b) { return a *= b; }
    friend Wrapping operator*(int a, Wrapping b) { return b *= a; }

private:
    static Wrapping fromBits(uint32_t bits) { return (int)bits; }

    uint32_t bits_;
};

// Shifts go by the lowest five bits of the count (six for 64 bits).
inline int shl(int value, int count) { return (int)((uint32_t)value << (count & 31)); }
inline int shr(int value, int count) { return value >> (count & 31); }
inline int ushr(int value, int count) { return (int)((uint32_t)value >> (count & 31)); }  // zeros come in
inline int64_t ushr64(int64_t value, int count) { return (int64_t)((uint64_t)value >> (count & 63)); }

// Division throws when it is by zero, and wraps for the one quotient that doesn't fit.
inline int divide(int a, int b) {
    if (b == 0) throw DivisionError("/ by zero");
    return b == -1 ? (int)(0u - (uint32_t)a) : a / b;
}
inline int modulo(int a, int b) {  // with a's sign
    if (b == 0) throw DivisionError("/ by zero");
    return b == -1 ? 0 : a % b;
}
inline int64_t divide64(int64_t a, int64_t b) {
    if (b == 0) throw DivisionError("/ by zero");
    return b == -1 ? (int64_t)(0u - (uint64_t)a) : a / b;
}

// Towards zero; what doesn't fit becomes the nearest int, and NaN 0.
inline int truncToInt(double value) {
    if (value != value) return 0;
    if (value >= 2147483647.0) return INT32_MAX;
    if (value <= -2147483648.0) return INT32_MIN;
    return (int)value;
}

// truncToInt(sqrt(value)), without the double that the processor of a PlayStation 2 lacks; 0 for what is less than 0.
inline int wholeRoot(int value) {
    if (value <= 0) return 0;
    uint32_t root;
#ifdef _EE
    float near = (float)value;
    __asm__("sqrt.s %0, %0" : "+f"(near));
    root = (uint32_t)near;
#else
    root = (uint32_t)std::sqrt((float)value);
#endif
    while (root * root > (uint32_t)value) root--;  // a float is at most a little beside it
    while ((root + 1) * (root + 1) <= (uint32_t)value) root++;
    return (int)root;
}

// Several numbers by the same one, which is more than 0, all of them less than 2^24 from 0 and the results less than 2^20. The same as with "/", but the
// processor of a PlayStation 2 takes 37 cycles for each of those.
class Divider {
public:
#ifdef _EE
    explicit Divider(int by) : by_(by), part_(1.0f / (float)by) {}
    int operator()(int value) const {
        const int size = value < 0 ? -value : value;
        int result = (int)((float)size * part_);  // at most a little beside it
        const int rest = size - result * by_;
        if (rest < 0) result--;
        else if (rest >= by_) result++;
        return value < 0 ? -result : result;
    }

private:
    const int by_;
    const float part_;
#else
    explicit Divider(int by) : by_(by) {}
    int operator()(int value) const { return value / by_; }

private:
    const int by_;
#endif
};

// truncToInt(sqrt(value) + 0.99), the same way
inline int wholeRootUp(int value) {
    const int root = wholeRoot(value);
    return root + ((int64_t)(value - root * root) * 10000 > (int64_t)root * 200 ? 1 : 0);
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
