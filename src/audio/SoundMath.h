// What volumes and pitches are calculated with. The original's has 64 bits. A PlayStation 2 would do that in many small steps, for
// each note a hundred times a second; with 32 bits it has an instruction for each, and the difference can't be heard.
#ifndef RT4_SOUNDMATH_H
#define RT4_SOUNDMATH_H

#include <cmath>
#include <cstring>

#include "core/Arithmetic.h"

namespace rt4 {

#ifdef _EE

typedef float SoundReal;
inline int soundInt(SoundReal value) { return (int)value; }
inline SoundReal soundRoot(SoundReal value) {  // std::sqrt would be the C library's
    SoundReal root;
    __asm__("sqrt.s %0, %1" : "=f"(root) : "f"(value));
    return root;
}
// Of 2 or a half; the C library's takes five times as long. Off by less than a hundredth of a cent, as a pitch.
inline SoundReal soundPower(SoundReal base, SoundReal exponent) {
    if (base < 1.0f) exponent = -exponent;
    if (exponent < -126.0f) return 0.0f;
    const int whole = (int)(exponent + 1024.5f) - 1024;  // the nearest
    const float part = (exponent - (float)whole) * 0.69314718f;
    float power = 1.0f + part * (1.0f + part * (0.5f + part * (0.16666667f + part * (0.041666667f + part * 0.0083333333f))));
    const int bits = bitsOf(power) + whole * (1 << 23);
    std::memcpy(&power, &bits, sizeof power);
    return power;
}

#else

typedef double SoundReal;
inline int soundInt(SoundReal value) { return truncToInt(value); }
inline SoundReal soundRoot(SoundReal value) { return std::sqrt(value); }
inline SoundReal soundPower(SoundReal base, SoundReal exponent) { return std::pow(base, exponent); }

#endif

} // namespace rt4

#endif
