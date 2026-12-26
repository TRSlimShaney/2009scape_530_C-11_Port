#include "core/MonotonicClock.h"

#include <chrono>
#include <mutex>

namespace rt4 {

namespace {

std::mutex s_lock;
int64_t s_previous = 0;

template <typename Unit, typename Clock>
int64_t since(Clock clock) { return (int64_t)std::chrono::duration_cast<Unit>(clock.time_since_epoch()).count(); }

} // namespace

std::atomic<int64_t> MonotonicClock::leapMillis(0);

int64_t MonotonicClock::currentTimeMillis() {
    std::lock_guard<std::mutex> lock(s_lock);
    const int64_t now = since<std::chrono::milliseconds>(std::chrono::system_clock::now());
    if (s_previous > now) leapMillis += s_previous - now;
    s_previous = now;
    return leapMillis + now;
}

int64_t MonotonicClock::nanoseconds() { return since<std::chrono::nanoseconds>(std::chrono::steady_clock::now()); }

} // namespace rt4
