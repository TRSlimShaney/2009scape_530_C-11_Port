// Java arithmetic semantics. In C++ signed overflow is undefined behaviour,
// shift counts are not masked, and float-to-int casts are not saturating.
// Every site where the Java code depends on those rules goes through these helpers.
#ifndef RT4_JVM_JMATH_H
#define RT4_JVM_JMATH_H

#include <cmath>
#include <cstring>
#include "jtypes.h"
#include "Exceptions.h"

namespace jvm {

// ---- wrapping int arithmetic -------------------------------------------------
inline int iadd(int a, int b) { return (int)((uint32_t)a + (uint32_t)b); }
inline int isub(int a, int b) { return (int)((uint32_t)a - (uint32_t)b); }
inline int imul(int a, int b) { return (int)((uint32_t)a * (uint32_t)b); }
inline int ineg(int a)         { return (int)(0u - (uint32_t)a); }

inline int64_t ladd(int64_t a, int64_t b) { return (int64_t)((uint64_t)a + (uint64_t)b); }
inline int64_t lsub(int64_t a, int64_t b) { return (int64_t)((uint64_t)a - (uint64_t)b); }
inline int64_t lmul(int64_t a, int64_t b) { return (int64_t)((uint64_t)a * (uint64_t)b); }
inline int64_t lneg(int64_t a)          { return (int64_t)(0ull - (uint64_t)a); }

// Java: x / 0 throws, and MIN / -1 == MIN (UB in C++).
inline int idiv(int a, int b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return ineg(a);
    return a / b;
}
inline int irem(int a, int b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return 0;
    return a % b;
}
inline int64_t ldiv(int64_t a, int64_t b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return lneg(a);
    return a / b;
}
inline int64_t lrem(int64_t a, int64_t b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return 0;
    return a % b;
}

// ---- shifts (Java masks the count: &31 for int, &63 for long) ----------------
inline int ishl(int a, int n)  { return (int)((uint32_t)a << (n & 31)); }
inline int ishr(int a, int n)  { return a >> (n & 31); }
inline int iushr(int a, int n) { return (int)((uint32_t)a >> (n & 31)); }

inline int64_t lshl(int64_t a, int n)  { return (int64_t)((uint64_t)a << (n & 63)); }
inline int64_t lshr(int64_t a, int n)  { return a >> (n & 63); }
inline int64_t lushr(int64_t a, int n) { return (int64_t)((uint64_t)a >> (n & 63)); }

// ---- narrowing primitive conversions ----------------------------------------
inline int8_t  i2b(int v) { return (int8_t)(uint8_t)(uint32_t)v; }
inline uint16_t  i2c(int v) { return (uint16_t)(uint32_t)v; }
inline int16_t i2s(int v) { return (int16_t)(uint16_t)(uint32_t)v; }
inline int   l2i(int64_t v) { return (int)(uint32_t)(uint64_t)v; }

// Saturating conversions: NaN -> 0, out of range clamps (JLS 5.1.3).
inline int d2i(double v) {
    if (v != v) return 0;
    if (v >= 2147483647.0) return INT32_MAX;
    if (v <= -2147483648.0) return INT32_MIN;
    return (int)v;
}
inline int64_t d2l(double v) {
    if (v != v) return 0;
    if (v >= 9223372036854775807.0) return INT64_MAX;
    if (v <= -9223372036854775808.0) return INT64_MIN;
    return (int64_t)v;
}
inline int  f2i(float v) { return d2i((double)v); }
inline int64_t f2l(float v) { return d2l((double)v); }

// ---- bit reinterpretation ---------------------------------------------------
inline int floatToRawIntBits(float f) { int i; std::memcpy(&i, &f, 4); return i; }
inline float intBitsToFloat(int i)    { float f; std::memcpy(&f, &i, 4); return f; }
inline int64_t doubleToRawLongBits(double d) { int64_t l; std::memcpy(&l, &d, 8); return l; }
inline double longBitsToDouble(int64_t l)    { double d; std::memcpy(&d, &l, 8); return d; }

// ---- java.lang.Math odds and ends --------------------------------------------
inline int  iabs(int a)  { return a < 0 ? ineg(a) : a; }   // abs(MIN) == MIN
inline int64_t labs(int64_t a) { return a < 0 ? lneg(a) : a; }

} // namespace jvm

#endif
