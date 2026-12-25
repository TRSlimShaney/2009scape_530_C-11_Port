// Exact port of java.util.Random (48-bit LCG). The game only calls
// nextInt() and nextInt(bound); the rest is here for tests and Math.random().
#ifndef RT4_JVM_JRANDOM_H
#define RT4_JVM_JRANDOM_H

#include "JObject.h"
#include "jmath.h"

namespace jvm {

class JRandom : public JObject {
public:
    explicit JRandom(int64_t seed) { setSeed(seed); }
    JRandom();  // seeded from the clock, like new Random()

    void setSeed(int64_t seed) { seed_ = (uint64_t)(seed ^ kMultiplier) & kMask; }

    int nextInt() { return next(32); }

    int nextInt(int bound) {
        if (bound <= 0) throw IllegalArgumentException("bound must be positive");
        int r = next(31);
        int m = bound - 1;
        if ((bound & m) == 0) {
            r = (int)(((int64_t)bound * (int64_t)r) >> 31);
        } else {
            // Java: for (int u = r; u - (r = u % bound) + m < 0; u = next(31));
            // (relies on int overflow to reject the biased tail)
            for (int u = r;; u = next(31)) {
                r = u % bound;
                if (iadd(isub(u, r), m) >= 0) break;
            }
        }
        return r;
    }

    int64_t nextLong() { return ladd(lshl((int64_t)next(32), 32), (int64_t)next(32)); }
    bool nextBoolean() { return next(1) != 0; }
    float nextFloat() { return (float)next(24) / (float)(1 << 24); }
    double nextDouble() {
        return (double)ladd(lshl((int64_t)next(26), 27), (int64_t)next(27)) * (1.0 / (double)(1LL << 53));
    }
    void nextBytes(int8_t* bytes, int len) {
        for (int i = 0; i < len;) {
            for (int rnd = nextInt(), n = len - i < 4 ? len - i : 4; n-- > 0; rnd >>= 8) {
                bytes[i++] = i2b(rnd);
            }
        }
    }

protected:
    int next(int bits) {
        seed_ = (seed_ * kMultiplier + kAddend) & kMask;
        return (int)(uint32_t)(seed_ >> (48 - bits));
    }

private:
    static const uint64_t kMultiplier = 0x5DEECE66DULL;
    static const uint64_t kAddend = 0xBULL;
    static const uint64_t kMask = (1ULL << 48) - 1;
    uint64_t seed_;
};

// java.lang.Math.random(). Tests call seedMathRandom() for determinism.
double mathRandom();
void seedMathRandom(int64_t seed);

} // namespace jvm

#endif
