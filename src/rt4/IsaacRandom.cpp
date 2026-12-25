#include "rt4/IsaacRandom.h"

#include "rt4/GlobalConfig.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

constexpr int IsaacRandom::GOLDEN_RATIO;

IsaacRandom::IsaacRandom(jvm::JArray<int> seed) {
    rsl = JArray<int>(256);
    mem = JArray<int>(256);
    for (int i = 0; i < seed.length(); i++) {
        rsl[i] = seed[i];
    }
    init();
}

IsaacRandom::~IsaacRandom() {
}

void IsaacRandom::init() {
    using jvm::ishl;
    using jvm::iushr;
    int s0 = GOLDEN_RATIO;
    int s1 = GOLDEN_RATIO;
    int s2 = GOLDEN_RATIO;
    int s3 = GOLDEN_RATIO;
    int s4 = GOLDEN_RATIO;
    int s5 = GOLDEN_RATIO;
    int s6 = GOLDEN_RATIO;
    int s7 = GOLDEN_RATIO;
    int i;
    for (i = 0; i < 4; i++) {
        s7 ^= ishl(s6, 11);
        s4 += s7;
        s6 += s5;
        s6 ^= iushr(s5, 2);
        s5 += s4;
        s5 ^= ishl(s4, 8);
        s2 += s5;
        s3 += s6;
        s4 += s3;
        s4 ^= iushr(s3, 16);
        s3 += s2;
        s1 += s4;
        s3 ^= ishl(s2, 10);
        s0 += s3;
        s2 += s1;
        s2 ^= iushr(s1, 4);
        s1 += s0;
        s1 ^= ishl(s0, 8);
        s6 += s1;
        s7 += s2;
        s0 += s7;
        s0 ^= iushr(s7, 9);
        s5 += s0;
        s7 += s6;
    }
    for (i = 0; i < 256; i += 8) {
        s4 += rsl[i + 3];
        s3 += rsl[i + 4];
        s1 += rsl[i + 6];
        s7 += rsl[i];
        s5 += rsl[i + 2];
        s2 += rsl[i + 5];
        s0 += rsl[i + 7];
        s6 += rsl[i + 1];
        s7 ^= ishl(s6, 11);
        s6 += s5;
        s6 ^= iushr(s5, 2);
        s4 += s7;
        s5 += s4;
        s5 ^= ishl(s4, 8);
        s3 += s6;
        s4 += s3;
        s4 ^= iushr(s3, 16);
        s2 += s5;
        s3 += s2;
        s3 ^= ishl(s2, 10);
        s0 += s3;
        s1 += s4;
        s2 += s1;
        s2 ^= iushr(s1, 4);
        s1 += s0;
        s1 ^= ishl(s0, 8);
        s7 += s2;
        s0 += s7;
        s6 += s1;
        s0 ^= iushr(s7, 9);
        s7 += s6;
        mem[i] = s7;
        mem[i + 1] = s6;
        s5 += s0;
        mem[i + 2] = s5;
        mem[i + 3] = s4;
        mem[i + 4] = s3;
        mem[i + 5] = s2;
        mem[i + 6] = s1;
        mem[i + 7] = s0;
    }
    for (i = 0; i < 256; i += 8) {
        s1 += mem[i + 6];
        s2 += mem[i + 5];
        s3 += mem[i + 4];
        s6 += mem[i + 1];
        s5 += mem[i + 2];
        s7 += mem[i];
        s7 ^= ishl(s6, 11);
        s4 += mem[i + 3];
        s0 += mem[i + 7];
        s4 += s7;
        s6 += s5;
        s6 ^= iushr(s5, 2);
        s5 += s4;
        s3 += s6;
        s5 ^= ishl(s4, 8);
        s2 += s5;
        s4 += s3;
        s4 ^= iushr(s3, 16);
        s3 += s2;
        s3 ^= ishl(s2, 10);
        s1 += s4;
        s2 += s1;
        s2 ^= iushr(s1, 4);
        s0 += s3;
        s1 += s0;
        s7 += s2;
        s1 ^= ishl(s0, 8);
        s6 += s1;
        s0 += s7;
        s0 ^= iushr(s7, 9);
        s5 += s0;
        s7 += s6;
        mem[i] = s7;
        mem[i + 1] = s6;
        mem[i + 2] = s5;
        mem[i + 3] = s4;
        mem[i + 4] = s3;
        mem[i + 5] = s2;
        mem[i + 6] = s1;
        mem[i + 7] = s0;
    }
    isaac();
    count = 256;
}

int IsaacRandom::getNextKey() {
    if (GlobalConfig::USE_ISAAC) {
        if (count-- == 0) {
            isaac();
            count = 255;
        }
        return rsl[count];
    } else {
        return 0;
    }
}

void IsaacRandom::isaac() {
    b += ++c;
    for (int i = 0; i < 256; i++) {
        int x = mem[i];
        if ((i & 0x2) == 0) {
            if ((i & 0x1) == 0) {
                a ^= jvm::ishl(a, 13);
            } else {
                a ^= jvm::iushr(a, 6);
            }
        } else if ((i & 0x1) == 0) {
            a ^= jvm::ishl(a, 2);
        } else {
            a ^= jvm::iushr(a, 16);
        }
        a += mem[(i + 128) & 0xFF];
        int y;
        mem[i] = y = b + a + mem[(x >> 2) & 0xFF];
        rsl[i] = b = x + mem[((y >> 8) >> 2) & 0xFF];
    }
}

} // namespace rt4
