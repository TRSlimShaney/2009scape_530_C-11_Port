// Exact port of java.util.Random (48-bit LCG). The game only calls
// nextInt() and nextInt(bound); the rest is here for tests and Math.random().
#ifndef RT4_JVM_JRANDOM_H
#define RT4_JVM_JRANDOM_H

#include "JObject.h"
#include "jmath.h"

namespace jvm {

class JRandom : public JObject {
public:
    explicit JRandom(jlong seed) { setSeed(seed); }
    JRandom();  // seeded from the clock, like new Random()

    void setSeed(jlong seed) { seed_ = (uint64_t)(seed ^ kMultiplier) & kMask; }

    jint nextInt() { return next(32); }

    jint nextInt(jint bound) {
        if (bound <= 0) throw IllegalArgumentException("bound must be positive");
        jint r = next(31);
        jint m = bound - 1;
        if ((bound & m) == 0) {
            r = (jint)(((jlong)bound * (jlong)r) >> 31);
        } else {
            // Java: for (int u = r; u - (r = u % bound) + m < 0; u = next(31));
            // (relies on int overflow to reject the biased tail)
            for (jint u = r;; u = next(31)) {
                r = u % bound;
                if (iadd(isub(u, r), m) >= 0) break;
            }
        }
        return r;
    }

    jlong nextLong() { return ladd(lshl((jlong)next(32), 32), (jlong)next(32)); }
    jboolean nextBoolean() { return next(1) != 0; }
    jfloat nextFloat() { return (jfloat)next(24) / (jfloat)(1 << 24); }
    jdouble nextDouble() {
        return (jdouble)ladd(lshl((jlong)next(26), 27), (jlong)next(27)) * (1.0 / (jdouble)(1LL << 53));
    }
    void nextBytes(jbyte* bytes, jint len) {
        for (jint i = 0; i < len;) {
            for (jint rnd = nextInt(), n = len - i < 4 ? len - i : 4; n-- > 0; rnd >>= 8) {
                bytes[i++] = i2b(rnd);
            }
        }
    }

protected:
    jint next(int bits) {
        seed_ = (seed_ * kMultiplier + kAddend) & kMask;
        return (jint)(uint32_t)(seed_ >> (48 - bits));
    }

private:
    static const uint64_t kMultiplier = 0x5DEECE66DULL;
    static const uint64_t kAddend = 0xBULL;
    static const uint64_t kMask = (1ULL << 48) - 1;
    uint64_t seed_;
};

// java.lang.Math.random(). Tests call seedMathRandom() for determinism.
jdouble mathRandom();
void seedMathRandom(jlong seed);

} // namespace jvm

#endif
