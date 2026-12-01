// rt4/IsaacRandom.java -> C++11. Hand-ported.
#include "rt4/IsaacRandom.h"

#include "rt4/GlobalConfig.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IsaacRandom -----------------------------------------------------------

constexpr jint IsaacRandom::GOLDEN_RATIO;

// client!ij.<init> ([I)V
IsaacRandom::IsaacRandom(jvm::JArray<jint> seed) {
    this->rsl = JArray<jint>(256);
    this->mem = JArray<jint>(256);
    for (jint i = 0; i < seed.length(); i++) {
        this->rsl[i] = seed[i];
    }
    this->init();
}

IsaacRandom::~IsaacRandom() {
}

// client!ij.a (Z)V
void IsaacRandom::init() {
    using jvm::ishl;
    using jvm::iushr;
    jint s0 = GOLDEN_RATIO;
    jint s1 = GOLDEN_RATIO;
    jint s2 = GOLDEN_RATIO;
    jint s3 = GOLDEN_RATIO;
    jint s4 = GOLDEN_RATIO;
    jint s5 = GOLDEN_RATIO;
    jint s6 = GOLDEN_RATIO;
    jint s7 = GOLDEN_RATIO;
    jint i;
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
        s4 += this->rsl[i + 3];
        s3 += this->rsl[i + 4];
        s1 += this->rsl[i + 6];
        s7 += this->rsl[i];
        s5 += this->rsl[i + 2];
        s2 += this->rsl[i + 5];
        s0 += this->rsl[i + 7];
        s6 += this->rsl[i + 1];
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
        this->mem[i] = s7;
        this->mem[i + 1] = s6;
        s5 += s0;
        this->mem[i + 2] = s5;
        this->mem[i + 3] = s4;
        this->mem[i + 4] = s3;
        this->mem[i + 5] = s2;
        this->mem[i + 6] = s1;
        this->mem[i + 7] = s0;
    }
    for (i = 0; i < 256; i += 8) {
        s1 += this->mem[i + 6];
        s2 += this->mem[i + 5];
        s3 += this->mem[i + 4];
        s6 += this->mem[i + 1];
        s5 += this->mem[i + 2];
        s7 += this->mem[i];
        s7 ^= ishl(s6, 11);
        s4 += this->mem[i + 3];
        s0 += this->mem[i + 7];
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
        this->mem[i] = s7;
        this->mem[i + 1] = s6;
        this->mem[i + 2] = s5;
        this->mem[i + 3] = s4;
        this->mem[i + 4] = s3;
        this->mem[i + 5] = s2;
        this->mem[i + 6] = s1;
        this->mem[i + 7] = s0;
    }
    this->isaac();
    this->count = 256;
}

// client!ij.a (I)I
jint IsaacRandom::getNextKey() {
    if (GlobalConfig::USE_ISAAC) {
        if (this->count-- == 0) {
            this->isaac();
            this->count = 255;
        }
        return this->rsl[this->count];
    } else {
        return 0;
    }
}

// client!ij.b (I)V
void IsaacRandom::isaac() {
    this->b += ++this->c;
    for (jint i = 0; i < 256; i++) {
        jint x = this->mem[i];
        if ((i & 0x2) == 0) {
            if ((i & 0x1) == 0) {
                this->a ^= jvm::ishl(this->a, 13);
            } else {
                this->a ^= jvm::iushr(this->a, 6);
            }
        } else if ((i & 0x1) == 0) {
            this->a ^= jvm::ishl(this->a, 2);
        } else {
            this->a ^= jvm::iushr(this->a, 16);
        }
        this->a += this->mem[(i + 128) & 0xFF];
        jint y;
        this->mem[i] = y = this->b + this->a + this->mem[(x >> 2) & 0xFF];
        this->rsl[i] = this->b = x + this->mem[((y >> 8) >> 2) & 0xFF];
    }
}


} // namespace rt4
