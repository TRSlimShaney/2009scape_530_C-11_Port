// rt4/Timer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Timer.h"

#include "rt4/MillisTimer.h"
#include "rt4/NanoTimer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Timer -----------------------------------------------------------------

Timer::Timer() {
}

Timer::~Timer() {
}

// client!fi.a (B)Lclient!s;
jvm::Ref<Timer> Timer::create() {
    try {
        return jvm::jnew<NanoTimer>();
    } catch (const jvm::Throwable&) {
        return jvm::jnew<MillisTimer>();
    }
}


} // namespace rt4
