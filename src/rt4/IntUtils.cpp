// rt4/IntUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/IntUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IntUtils --------------------------------------------------------------

IntUtils::IntUtils() {
}

IntUtils::~IntUtils() {
}

// client!ra.b (III)I
jint IntUtils::pow(jint exponent, jint base) {
    jint result = 1;
    while (exponent > 1) {
        if ((exponent & 0x1) != 0) {
            result *= base;
        }
        base *= base;
        exponent >>= 1;
    }
    if (exponent == 1) {
        return result * base;
    } else {
        return result;
    }
}

// client!nb.a (BI)I
jint IntUtils::clp2(jint value) {
    jint n = value - 1;
    n |= jvm::iushr(n, 1);
    n |= jvm::iushr(n, 2);
    n |= jvm::iushr(n, 4);
    n |= jvm::iushr(n, 8);
    n |= jvm::iushr(n, 16);
    return n + 1;
}

// client!qi.b (II)I
jint IntUtils::bitCount(jint value) {
    jint count = 0;
    if ((value < 0) || (value >= 65536)) {
        count += 16;
        value = jvm::iushr(value, 0x10);
    }
    if (value >= 256) {
        count += 8;
        value = jvm::iushr(value, 0x8);
    }
    if (value >= 16) {
        count += 4;
        value = jvm::iushr(value, 0x4);
    }
    if (value >= 4) {
        value = jvm::iushr(value, 0x2);
        count += 2;
    }
    if (value >= 1) {
        value = jvm::iushr(value, 0x1);
        count++;
    }
    return value + count;
}

// client!gd.a (IIBI)I
jint IntUtils::clamp(jint max_, jint value, jint min_) {
    return min_ > value ? min_ : value > max_ ? max_ : value;
}

// client!bn.a (III)I
jint IntUtils::bitReverse(jint bits, jint value) {
    jint result = 0;
    while (bits > 0) {
        result = (result << 1) | (value & 0x1);
        value = jvm::iushr(value, 0x1);
        bits--;
    }
    return result;
}

// client!uc.a (II)I
jint IntUtils::bitCountFast(jint v) {
    jint a = ((jvm::iushr(v, 1)) & -715827883) + (v & 0x55555555);
    jint b = ((jvm::iushr(a, 2)) & 0x33333333) + (a & 0x33333333);
    jint c = ((jvm::iushr(b, 4)) + b) & 0xF0F0F0F;
    jint d = c + (jvm::iushr(c, 8));
    jint e = d + (jvm::iushr(d, 16));
    return e & 0xFF;
}

// client!ra.a (BI)Z
jboolean IntUtils::isPowerOfTwo(jint v) {
    return v == (-v & v);
}


} // namespace rt4
