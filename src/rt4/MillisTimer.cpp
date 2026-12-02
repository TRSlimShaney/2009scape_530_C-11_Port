// rt4/MillisTimer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MillisTimer.h"

#include "rt4/MonotonicClock.h"
#include "rt4/ThreadUtils.h"
#include "rt4/Timer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MillisTimer -----------------------------------------------------------

// client!lj.<init> ()V
MillisTimer::MillisTimer() {
    this->sampleTimes = jvm::JArray<jlong>(10);  // field initializer
    this->currentTime = MonotonicClock::currentTimeMillis();  // field initializer
    for (jint i = 0; i < 10; i++) {
        this->sampleTimes[i] = this->currentTime;
    }
}

MillisTimer::~MillisTimer() {
}

// client!lj.b (I)V
void MillisTimer::reset() {
    for (jint i = 0; i < 10; i++) {
        this->sampleTimes[i] = INT64_C(0);
    }
}

// client!lj.a (III)I
jint MillisTimer::sleep(jint minSleep, jint maxSleep) {
    jint prevSleepTime = this->sleepTime;
    jint prevTickRate = this->tickRate;
    this->tickRate = 300;
    this->sleepTime = 1;
    this->currentTime = MonotonicClock::currentTimeMillis();
    if (this->sampleTimes[this->sampleIndex] == INT64_C(0)) {
        this->tickRate = prevTickRate;
        this->sleepTime = prevSleepTime;
    } else if (this->sampleTimes[this->sampleIndex] < this->currentTime) {
        this->tickRate = (jint)(jvm::ldiv((jlong)(maxSleep * 2560), (this->currentTime - this->sampleTimes[this->sampleIndex])));
    }
    if (this->tickRate < 25) {
        this->tickRate = 25;
    }
    if (this->tickRate > 256) {
        this->tickRate = 256;
        this->sleepTime = (jint)((jlong)maxSleep - (this->currentTime - this->sampleTimes[this->sampleIndex]) / INT64_C(10));
    }
    if (maxSleep < this->sleepTime) {
        this->sleepTime = maxSleep;
    }
    this->sampleTimes[this->sampleIndex] = this->currentTime;
    this->sampleIndex = (this->sampleIndex + 1) % 10;
    jint i = 0;
    if (this->sleepTime > 1) {
        for (i = 0; i < 10; i++) {
            if (this->sampleTimes[i] != INT64_C(0)) {
                this->sampleTimes[i] += this->sleepTime;
            }
        }
    }
    if (minSleep > this->sleepTime) {
        this->sleepTime = minSleep;
    }
    ThreadUtils::sleep((jlong)this->sleepTime);
    i = 0;
    while (this->tickAccumulator < 256) {
        this->tickAccumulator += this->tickRate;
        i++;
    }
    this->tickAccumulator &= 0xFF;
    return i;
}

jint MillisTimer::count(jint minSleep, jint maxSleep) {
    return 1;
}


} // namespace rt4
