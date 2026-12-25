#include "rt4/NanoTimer.h"

#include "rt4/ThreadUtils.h"
#include "rt4/Timer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

NanoTimer::NanoTimer() {
    nextTickNano = jvm::nanoTime();
}

NanoTimer::~NanoTimer() {
}

void NanoTimer::reset() {
    nextTickNano = jvm::nanoTime();
}

int NanoTimer::sleep(int minSleep, int tickInterval) {
    int64_t minSleepNano = (int64_t)minSleep * INT64_C(1000000);
    int64_t sleepNano = nextTickNano - jvm::nanoTime();
    if (minSleepNano > sleepNano) {
        sleepNano = minSleepNano;
    }
    ThreadUtils::sleep(sleepNano / INT64_C(1000000));
    int ticks = 0;
    int64_t now = jvm::nanoTime();
    while (ticks < 10 && ((ticks < 1) || (nextTickNano < now))) {
        ticks++;
        nextTickNano += (int64_t)tickInterval * INT64_C(1000000);
    }
    if (now > nextTickNano) {
        nextTickNano = now;
    }
    return ticks;
}

int NanoTimer::count(int minSleep, int tickInterval) {
    int64_t minSleepNano = (int64_t)minSleep * INT64_C(1000000);
    int64_t sleepNano = nextTickNano - jvm::nanoTime();
    if (minSleepNano > sleepNano) {
        sleepNano = minSleepNano;
    }
    int ticks = 0;
    int64_t now = jvm::nanoTime();
    while (ticks < 10 && ((ticks < 1) || (nextTickNano < now))) {
        ticks++;
        nextTickNano += (int64_t)tickInterval * INT64_C(1000000);
    }
    if (now > nextTickNano) {
        nextTickNano = now;
    }
    return ticks;
}

} // namespace rt4
