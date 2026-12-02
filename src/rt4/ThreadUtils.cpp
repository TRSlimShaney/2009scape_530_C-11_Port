// rt4/ThreadUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ThreadUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ThreadUtils -----------------------------------------------------------

ThreadUtils::ThreadUtils() {
}

ThreadUtils::~ThreadUtils() {
}

// client!sk.a (JI)V
void ThreadUtils::sleep(jlong millis) {
    if (millis <= INT64_C(0)) {
        return;
    }
    if (millis % INT64_C(10) == INT64_C(0)) {
        ThreadUtils::sleepUninterruptibly(millis - INT64_C(1));
        ThreadUtils::sleepUninterruptibly(INT64_C(1));
    } else {
        ThreadUtils::sleepUninterruptibly(millis);
    }
}

// client!rm.a (JB)V
void ThreadUtils::sleepUninterruptibly(jlong millis) {
    RT4_NOT_PORTED("ThreadUtils.sleepUninterruptibly(long)");
    /* Java:
    {
        try {
            Thread.sleep(millis);
        } catch (InterruptedException ignored) {
        }
    }
    */
}


} // namespace rt4
