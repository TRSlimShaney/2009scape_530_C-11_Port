#include "rt4/MonotonicClock.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int64_t MonotonicClock::leapMillis;
int64_t MonotonicClock::previous;
jvm::Monitor MonotonicClock::classMonitor;

MonotonicClock::MonotonicClock() {
}

MonotonicClock::~MonotonicClock() {
}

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
