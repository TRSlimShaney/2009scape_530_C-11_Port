#include "core/MonotonicClock.h"

#include <mutex>

#include "jvm/JSystem.h"

namespace rt4 {

namespace {

std::mutex s_lock;
int64_t s_previous = 0;

} // namespace

std::atomic<int64_t> MonotonicClock::leapMillis(0);

int64_t MonotonicClock::currentTimeMillis() {
    std::lock_guard<std::mutex> lock(s_lock);
    const int64_t now = jvm::currentTimeMillis();
    if (s_previous > now) leapMillis += s_previous - now;
    s_previous = now;
    return leapMillis + now;
}

} // namespace rt4
