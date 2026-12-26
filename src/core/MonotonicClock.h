#ifndef RT4_MONOTONICCLOCK_H
#define RT4_MONOTONICCLOCK_H

#include <atomic>
#include <cstdint>

namespace rt4 {

// The time of day in milliseconds since 1970, but never going back when the computer's clock does.
class MonotonicClock {
public:
    static std::atomic<int64_t> leapMillis;  // how far it is ahead of the computer's; the tests set it
    static int64_t currentTimeMillis();
    static int64_t nanoseconds();  // to measure with: since some time or other
};

} // namespace rt4

#endif
