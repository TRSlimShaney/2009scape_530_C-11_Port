#include "rt4/IntUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

IntUtils::IntUtils() {
}

IntUtils::~IntUtils() {
}

int IntUtils::pow(int exponent, int base) {
    int result = 1;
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

int IntUtils::clp2(int value) {
    int n = value - 1;
    n |= jvm::iushr(n, 1);
    n |= jvm::iushr(n, 2);
    n |= jvm::iushr(n, 4);
    n |= jvm::iushr(n, 8);
    n |= jvm::iushr(n, 16);
    return n + 1;
}

int IntUtils::bitCount(int value) {
    int count = 0;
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

int IntUtils::clamp(int max_, int value, int min_) {
    return min_ > value ? min_ : value > max_ ? max_ : value;
}

int IntUtils::bitReverse(int bits, int value) {
    int result = 0;
    while (bits > 0) {
        result = (result << 1) | (value & 0x1);
        value = jvm::iushr(value, 0x1);
        bits--;
    }
    return result;
}

int IntUtils::bitCountFast(int v) {
    int a = ((jvm::iushr(v, 1)) & -715827883) + (v & 0x55555555);
    int b = ((jvm::iushr(a, 2)) & 0x33333333) + (a & 0x33333333);
    int c = ((jvm::iushr(b, 4)) + b) & 0xF0F0F0F;
    int d = c + (jvm::iushr(c, 8));
    int e = d + (jvm::iushr(d, 16));
    return e & 0xFF;
}

bool IntUtils::isPowerOfTwo(int v) {
    return v == (-v & v);
}

} // namespace rt4
