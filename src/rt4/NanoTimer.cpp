// rt4/NanoTimer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/NanoTimer.h"

#include "rt4/ThreadUtils.h"
#include "rt4/Timer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- NanoTimer -------------------------------------------------------------

NanoTimer::NanoTimer() {
    this->nextTickNano = jvm::nanoTime();  // field initializer
}

NanoTimer::~NanoTimer() {
}

// client!om.b (I)V
void NanoTimer::reset() {
    this->nextTickNano = jvm::nanoTime();
}

// client!om.a (III)I
jint NanoTimer::sleep(jint minSleep, jint tickInterval) {
    jlong minSleepNano = (jlong)minSleep * INT64_C(1000000);
    jlong sleepNano = this->nextTickNano - jvm::nanoTime();
    if (minSleepNano > sleepNano) {
        sleepNano = minSleepNano;
    }
    ThreadUtils::sleep(sleepNano / INT64_C(1000000));
    jint ticks = 0;
    jlong now = jvm::nanoTime();
    while (ticks < 10 && ((ticks < 1) || (this->nextTickNano < now))) {
        ticks++;
        this->nextTickNano += (jlong)tickInterval * INT64_C(1000000);
    }
    if (now > this->nextTickNano) {
        this->nextTickNano = now;
    }
    return ticks;
}

jint NanoTimer::count(jint minSleep, jint tickInterval) {
    jlong minSleepNano = (jlong)minSleep * INT64_C(1000000);
    jlong sleepNano = this->nextTickNano - jvm::nanoTime();
    if (minSleepNano > sleepNano) {
        sleepNano = minSleepNano;
    }
    jint ticks = 0;
    jlong now = jvm::nanoTime();
    while (ticks < 10 && ((ticks < 1) || (this->nextTickNano < now))) {
        ticks++;
        this->nextTickNano += (jlong)tickInterval * INT64_C(1000000);
    }
    if (now > this->nextTickNano) {
        this->nextTickNano = now;
    }
    return ticks;
}


} // namespace rt4
