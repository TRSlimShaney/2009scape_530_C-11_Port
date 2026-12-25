#include "core/MonotonicClock.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

int64_t MonotonicClock::leapMillis;
int64_t MonotonicClock::previous;
jvm::Monitor MonotonicClock::classMonitor;

int64_t MonotonicClock::currentTimeMillis() {
    JSYNCHRONIZED(classMonitor);
    int64_t now = jvm::currentTimeMillis();
    if (previous > now) {
        leapMillis += previous - now;
    }
    previous = now;
    return leapMillis + now;
}

} // namespace rt4
