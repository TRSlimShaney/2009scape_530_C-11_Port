// rt4/MonotonicClock.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MonotonicClock.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MonotonicClock --------------------------------------------------------

jlong MonotonicClock::leapMillis;
jlong MonotonicClock::previous;
jvm::Monitor MonotonicClock::classMonitor;

MonotonicClock::MonotonicClock() {
}

MonotonicClock::~MonotonicClock() {
}

// signlink!ad.a (B)J
jlong MonotonicClock::currentTimeMillis() {
    JSYNCHRONIZED(classMonitor);
    jlong now = jvm::currentTimeMillis();
    if (MonotonicClock::previous > now) {
        MonotonicClock::leapMillis += MonotonicClock::previous - now;
    }
    MonotonicClock::previous = now;
    return MonotonicClock::leapMillis + now;
}


} // namespace rt4
