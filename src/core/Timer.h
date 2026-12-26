#ifndef RT4_TIMER_H
#define RT4_TIMER_H

#include <cstdint>

#include "core/Object.h"

namespace rt4 {

// Tells how many of the game's steps are due, so that they come at a steady rate.
class Timer : public Object {
public:
    Timer() { reset(); }

    void reset();
    int count(int interval);  // the steps that are due since the last call, 10 at most; the interval is in milliseconds
    int64_t untilNext() const;  // nanoseconds, less than 0 if it is late

private:
    int64_t next_;  // when the next step is due, in nanoseconds
};

} // namespace rt4

#endif
