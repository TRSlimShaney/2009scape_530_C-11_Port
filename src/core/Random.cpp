#include "core/Random.h"

#include <chrono>
#include <mutex>
#include <random>

namespace rt4 {

namespace {

int64_t newSeed() {
    std::random_device device;
    const int64_t now = std::chrono::steady_clock::now().time_since_epoch().count();
    return (int64_t)(((uint64_t)device() << 32) | device()) ^ now;
}

std::mutex s_lock;

Random& shared() {
    static Random random;
    return random;
}

} // namespace

Random::Random() { setSeed(newSeed()); }

double randomDouble() {
    std::lock_guard<std::mutex> lock(s_lock);
    return shared().nextDouble();
}

void seedRandomDouble(int64_t seed) {
    std::lock_guard<std::mutex> lock(s_lock);
    shared().setSeed(seed);
}

} // namespace rt4
