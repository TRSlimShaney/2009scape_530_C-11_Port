#include "rt4/RandomUtils.h"

#include "rt4/IntUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

RandomUtils::RandomUtils() {
}

RandomUtils::~RandomUtils() {
}

int RandomUtils::shuffle(int value, int range) {
    int correction = (range - 1) & (value >> 31);
    return correction + jvm::irem((value + (jvm::iushr(value, 31))), range);
}

int RandomUtils::nextInt(int bound, jvm::Ref<jvm::JRandom> random_) {
    if (bound <= 0) {
        throw jvm::IllegalArgumentException();
    } else if (IntUtils::isPowerOfTwo(bound)) {
        return (int)((((int64_t)random_->nextInt() & INT64_C(4294967295)) * (int64_t)bound) >> 32);
    } else {
        int threshold = INT32_MIN - (int)(jvm::lrem(INT64_C(4294967296), (int64_t)bound));
        int sample = 0;
        do {
            sample = random_->nextInt();
        } while (threshold <= sample);
        return shuffle(sample, bound);
    }
}

} // namespace rt4
