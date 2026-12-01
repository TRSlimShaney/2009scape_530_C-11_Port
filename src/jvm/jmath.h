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
inline jint iadd(jint a, jint b) { return (jint)((uint32_t)a + (uint32_t)b); }
inline jint isub(jint a, jint b) { return (jint)((uint32_t)a - (uint32_t)b); }
inline jint imul(jint a, jint b) { return (jint)((uint32_t)a * (uint32_t)b); }
inline jint ineg(jint a)         { return (jint)(0u - (uint32_t)a); }

inline jlong ladd(jlong a, jlong b) { return (jlong)((uint64_t)a + (uint64_t)b); }
inline jlong lsub(jlong a, jlong b) { return (jlong)((uint64_t)a - (uint64_t)b); }
inline jlong lmul(jlong a, jlong b) { return (jlong)((uint64_t)a * (uint64_t)b); }
inline jlong lneg(jlong a)          { return (jlong)(0ull - (uint64_t)a); }

// Java: x / 0 throws, and MIN / -1 == MIN (UB in C++).
inline jint idiv(jint a, jint b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return ineg(a);
    return a / b;
}
inline jint irem(jint a, jint b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return 0;
    return a % b;
}
inline jlong ldiv(jlong a, jlong b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return lneg(a);
    return a / b;
}
inline jlong lrem(jlong a, jlong b) {
    if (b == 0) throw ArithmeticException("/ by zero");
    if (b == -1) return 0;
    return a % b;
}

// ---- shifts (Java masks the count: &31 for int, &63 for long) ----------------
inline jint ishl(jint a, jint n)  { return (jint)((uint32_t)a << (n & 31)); }
inline jint ishr(jint a, jint n)  { return a >> (n & 31); }
inline jint iushr(jint a, jint n) { return (jint)((uint32_t)a >> (n & 31)); }

inline jlong lshl(jlong a, jint n)  { return (jlong)((uint64_t)a << (n & 63)); }
inline jlong lshr(jlong a, jint n)  { return a >> (n & 63); }
inline jlong lushr(jlong a, jint n) { return (jlong)((uint64_t)a >> (n & 63)); }

// ---- narrowing primitive conversions ----------------------------------------
inline jbyte  i2b(jint v) { return (jbyte)(uint8_t)(uint32_t)v; }
inline jchar  i2c(jint v) { return (jchar)(uint32_t)v; }
inline jshort i2s(jint v) { return (jshort)(uint16_t)(uint32_t)v; }
inline jint   l2i(jlong v) { return (jint)(uint32_t)(uint64_t)v; }

// Saturating conversions: NaN -> 0, out of range clamps (JLS 5.1.3).
inline jint d2i(jdouble v) {
    if (v != v) return 0;
    if (v >= 2147483647.0) return JINT_MAX;
    if (v <= -2147483648.0) return JINT_MIN;
    return (jint)v;
}
inline jlong d2l(jdouble v) {
    if (v != v) return 0;
    if (v >= 9223372036854775807.0) return JLONG_MAX;
    if (v <= -9223372036854775808.0) return JLONG_MIN;
    return (jlong)v;
}
inline jint  f2i(jfloat v) { return d2i((jdouble)v); }
inline jlong f2l(jfloat v) { return d2l((jdouble)v); }

// ---- bit reinterpretation ---------------------------------------------------
inline jint floatToRawIntBits(jfloat f) { jint i; std::memcpy(&i, &f, 4); return i; }
inline jfloat intBitsToFloat(jint i)    { jfloat f; std::memcpy(&f, &i, 4); return f; }
inline jlong doubleToRawLongBits(jdouble d) { jlong l; std::memcpy(&l, &d, 8); return l; }
inline jdouble longBitsToDouble(jlong l)    { jdouble d; std::memcpy(&d, &l, 8); return d; }

// ---- java.lang.Math odds and ends --------------------------------------------
inline jint  iabs(jint a)  { return a < 0 ? ineg(a) : a; }   // abs(MIN) == MIN
inline jlong labs(jlong a) { return a < 0 ? lneg(a) : a; }

} // namespace jvm

#endif
