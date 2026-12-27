#include "net/IsaacRandom.h"

#include "client/Client.h"
#include "config/GlobalConfig.h"
#include "core/UniqueArray.h"

namespace rt4 {

namespace {

void mix(uint32_t (&s)[8]) {
    s[0] ^= s[1] << 11, s[3] += s[0], s[1] += s[2];
    s[1] ^= s[2] >> 2, s[4] += s[1], s[2] += s[3];
    s[2] ^= s[3] << 8, s[5] += s[2], s[3] += s[4];
    s[3] ^= s[4] >> 16, s[6] += s[3], s[4] += s[5];
    s[4] ^= s[5] << 10, s[7] += s[4], s[5] += s[6];
    s[5] ^= s[6] >> 4, s[0] += s[5], s[6] += s[7];
    s[6] ^= s[7] << 8, s[1] += s[6], s[7] += s[0];
    s[7] ^= s[0] >> 9, s[2] += s[7], s[0] += s[1];
}

} // namespace

IsaacRandom::IsaacRandom(ArrayView<const int> seed) {
    for (int i = 0; i < 256; i++) results_[i] = i < seed.length() ? (uint32_t)seed.at(i) : 0;
    uint32_t state[8];
    for (uint32_t& s : state) s = 0x9E3779B9u;  // the golden ratio
    for (int i = 0; i < 4; i++) mix(state);
    for (const uint32_t* source : {results_, memory_}) {
        for (int i = 0; i < 256; i += 8) {
            for (int j = 0; j < 8; j++) state[j] += source[i + j];
            mix(state);
            for (int j = 0; j < 8; j++) memory_[i + j] = state[j];
        }
    }
    refill();
}

int IsaacRandom::getNextKey() {
    if (!theClient().config.USE_ISAAC) return 0;
    if (left_ == 0) refill();
    return (int)results_[--left_];
}

void IsaacRandom::refill() {
    b_ += ++c_;
    for (int i = 0; i < 256; i++) {
        const uint32_t x = memory_[i];
        switch (i & 3) {
            case 0: a_ ^= a_ << 13; break;
            case 1: a_ ^= a_ >> 6; break;
            case 2: a_ ^= a_ << 2; break;
            case 3: a_ ^= a_ >> 16; break;
        }
        a_ += memory_[(i + 128) & 0xFF];
        const uint32_t y = memory_[i] = memory_[(x >> 2) & 0xFF] + a_ + b_;
        results_[i] = b_ = memory_[(y >> 10) & 0xFF] + x;
    }
    left_ = 256;
}

} // namespace rt4
