#include "rt4/MillisTimer.h"

#include "rt4/MonotonicClock.h"
#include "rt4/ThreadUtils.h"
#include "rt4/Timer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MillisTimer::MillisTimer() {
    sampleTimes = jvm::JArray<int64_t>(10);
    currentTime = MonotonicClock::currentTimeMillis();
    for (int i = 0; i < 10; i++) {
        sampleTimes[i] = currentTime;
    }
}

MillisTimer::~MillisTimer() {
}

void MillisTimer::reset() {
    for (int i = 0; i < 10; i++) {
        sampleTimes[i] = INT64_C(0);
    }
}

int MillisTimer::sleep(int minSleep, int maxSleep) {
    int prevSleepTime = sleepTime;
    int prevTickRate = tickRate;
    tickRate = 300;
    sleepTime = 1;
    currentTime = MonotonicClock::currentTimeMillis();
    if (sampleTimes[sampleIndex] == INT64_C(0)) {
        tickRate = prevTickRate;
        sleepTime = prevSleepTime;
    } else if (sampleTimes[sampleIndex] < currentTime) {
        tickRate = (int)(jvm::ldiv((int64_t)(maxSleep * 2560), (currentTime - sampleTimes[sampleIndex])));
    }
    if (tickRate < 25) {
        tickRate = 25;
    }
    if (tickRate > 256) {
        tickRate = 256;
        sleepTime = (int)((int64_t)maxSleep - (currentTime - sampleTimes[sampleIndex]) / INT64_C(10));
    }
    if (maxSleep < sleepTime) {
        sleepTime = maxSleep;
    }
    sampleTimes[sampleIndex] = currentTime;
    sampleIndex = (sampleIndex + 1) % 10;
    int i = 0;
    if (sleepTime > 1) {
        for (i = 0; i < 10; i++) {
            if (sampleTimes[i] != INT64_C(0)) {
                sampleTimes[i] += sleepTime;
            }
        }
    }
    if (minSleep > sleepTime) {
        sleepTime = minSleep;
    }
    ThreadUtils::sleep((int64_t)sleepTime);
    i = 0;
    while (tickAccumulator < 256) {
        tickAccumulator += tickRate;
        i++;
    }
    tickAccumulator &= 0xFF;
    return i;
}

int MillisTimer::count(int minSleep, int maxSleep) {
    return 1;
}

} // namespace rt4
