#include "core/Timer.h"

#include "core/MillisTimer.h"
#include "core/NanoTimer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Timer::Timer() {
}

Timer::~Timer() {
}

Ref<Timer> Timer::create() {
    try {
        return makeRef<NanoTimer>();
    } catch (const jvm::Throwable&) {
        return makeRef<MillisTimer>();
    }
}

} // namespace rt4
