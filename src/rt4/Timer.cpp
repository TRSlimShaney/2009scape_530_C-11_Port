#include "rt4/Timer.h"

#include "rt4/MillisTimer.h"
#include "rt4/NanoTimer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Timer::Timer() {
}

Timer::~Timer() {
}

Ref<Timer> Timer::create() {
    try {
        return jnew<NanoTimer>();
    } catch (const jvm::Throwable&) {
        return jnew<MillisTimer>();
    }
}

} // namespace rt4
