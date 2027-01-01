// What volumes and pitches are calculated with. The original's has 64 bits. A PlayStation 2 would do that in many small steps, for
// each note a hundred times a second; with 32 bits it has an instruction for each, and the difference can't be heard.
#ifndef RT4_SOUNDMATH_H
#define RT4_SOUNDMATH_H

#include <cmath>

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

#else

typedef double SoundReal;
inline int soundInt(SoundReal value) { return truncToInt(value); }
inline SoundReal soundRoot(SoundReal value) { return std::sqrt(value); }

#endif

inline SoundReal soundPower(SoundReal base, SoundReal exponent) { return std::pow(base, exponent); }

} // namespace rt4

#endif
