// ISAAC, the cipher that disguises the packet numbers: client and server draw the same numbers from it.
#ifndef RT4_ISAACRANDOM_H
#define RT4_ISAACRANDOM_H

#include <cstdint>

#include "core/UniqueArray.h"


namespace rt4 {

class IsaacRandom {
public:
    explicit IsaacRandom(ArrayView<const int> seed);

    int getNextKey();

private:
    void refill();

    uint32_t results_[256];
    uint32_t memory_[256];
    uint32_t a_ = 0, b_ = 0, c_ = 0;
    int left_ = 0;
};

} // namespace rt4

#endif
