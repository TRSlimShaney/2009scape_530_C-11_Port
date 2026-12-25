#include "core/IntUtils.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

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
    n |= ushr(n, 1);
    n |= ushr(n, 2);
    n |= ushr(n, 4);
    n |= ushr(n, 8);
    n |= ushr(n, 16);
    return n + 1;
}

int IntUtils::bitCount(int value) {
    int count = 0;
    if ((value < 0) || (value >= 65536)) {
        count += 16;
        value = ushr(value, 0x10);
    }
    if (value >= 256) {
        count += 8;
        value = ushr(value, 0x8);
    }
    if (value >= 16) {
        count += 4;
        value = ushr(value, 0x4);
    }
    if (value >= 4) {
        value = ushr(value, 0x2);
        count += 2;
    }
    if (value >= 1) {
        value = ushr(value, 0x1);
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
        value = ushr(value, 0x1);
        bits--;
    }
    return result;
}

int IntUtils::bitCountFast(int v) {
    int a = (ushr(v, 1) & -715827883) + (v & 0x55555555);
    int b = (ushr(a, 2) & 0x33333333) + (a & 0x33333333);
    int c = (ushr(b, 4) + b) & 0xF0F0F0F;
    int d = c + ushr(c, 8);
    int e = d + ushr(d, 16);
    return e & 0xFF;
}

bool IntUtils::isPowerOfTwo(int v) {
    return v == (-v & v);
}

} // namespace rt4
