#include "core/RandomUtils.h"

#include "core/IntUtils.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

int RandomUtils::shuffle(int value, int range) {
    int correction = (range - 1) & (value >> 31);
    return correction + modulo(value + ushr(value, 31), range);
}

int RandomUtils::nextInt(int bound, Ref<Random> random_) {
    if (bound <= 0) {
        throw jvm::IllegalArgumentException();
    } else if (IntUtils::isPowerOfTwo(bound)) {
        return (int)((((int64_t)random_->nextInt() & INT64_C(4294967295)) * (int64_t)bound) >> 32);
    } else {
        int threshold = INT32_MIN - (int)(INT64_C(4294967296) % bound);
        int sample = 0;
        do {
            sample = random_->nextInt();
        } while (threshold <= sample);
        return shuffle(sample, bound);
    }
}

} // namespace rt4
