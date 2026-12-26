#include "core/Timer.h"

#include "core/MonotonicClock.h"


namespace rt4 {

void Timer::reset() { next_ = MonotonicClock::nanoseconds(); }

int Timer::count(int interval) {
    const int64_t now = MonotonicClock::nanoseconds();
    int steps = 0;
    do {
        steps++;
        next_ += interval * INT64_C(1000000);
    } while (steps < 10 && next_ < now);
    if (next_ < now) next_ = now;  // too late to catch up
    return steps;
}

} // namespace rt4
