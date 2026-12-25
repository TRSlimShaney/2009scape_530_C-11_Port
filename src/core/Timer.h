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
    int count(int interval);  // the steps since the last call, from 1 to 10; the interval is in milliseconds

private:
    int64_t next_;  // when the next step is due, in nanoseconds
};

} // namespace rt4

#endif
