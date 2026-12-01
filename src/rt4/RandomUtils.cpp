// rt4/RandomUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/RandomUtils.h"

#include "rt4/IntUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- RandomUtils -----------------------------------------------------------

RandomUtils::RandomUtils() {
}

RandomUtils::~RandomUtils() {
}

// client!d.c (III)I
jint RandomUtils::shuffle(jint value, jint range) {
    jint correction = (range - 1) & (value >> 31);
    return correction + jvm::irem((value + (jvm::iushr(value, 31))), range);
}

// client!ni.a (BILjava/util/Random;)I
jint RandomUtils::nextInt(jint bound, jvm::Ref<jvm::JRandom> random_) {
    if (bound <= 0) {
        throw jvm::IllegalArgumentException();
    } else if (IntUtils::isPowerOfTwo(bound)) {
        return (jint)((((jlong)random_->nextInt() & INT64_C(4294967295)) * (jlong)bound) >> 32);
    } else {
        jint threshold = JINT_MIN - (jint)(jvm::lrem(INT64_C(4294967296), (jlong)bound));
        jint sample = 0;
        do {
            sample = random_->nextInt();
        } while (threshold <= sample);
        return RandomUtils::shuffle(sample, bound);
    }
}


} // namespace rt4
