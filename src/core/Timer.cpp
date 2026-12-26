#include "core/Timer.h"

#include "core/MonotonicClock.h"

namespace rt4 {

void Timer::reset() { next_ = MonotonicClock::nanoseconds(); }

int Timer::count(int interval) {
    const int64_t now = MonotonicClock::nanoseconds(), length = interval * INT64_C(1000000);
    int steps = 0;
    for (; steps < 10 && next_ <= now; steps++) next_ += length;
    if (next_ <= now) next_ = now + length;  // too late to catch up
    return steps;
}

int64_t Timer::untilNext() const { return next_ - MonotonicClock::nanoseconds(); }

} // namespace rt4
