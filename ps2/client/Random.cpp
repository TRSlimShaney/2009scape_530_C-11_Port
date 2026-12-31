// In place of src/core/Random.cpp: the same numbers every time
#include "core/Random.h"

namespace rt4 {

Random::Random() { setSeed(530); }

static Random& shared() {
    static Random random(530);
    return random;
}

double randomDouble() { return shared().nextDouble(); }
void seedRandomDouble(int64_t seed) { shared().setSeed(seed); }

} // namespace rt4
