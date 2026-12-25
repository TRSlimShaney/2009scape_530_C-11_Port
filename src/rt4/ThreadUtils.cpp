#include "rt4/ThreadUtils.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

ThreadUtils::ThreadUtils() {
}

ThreadUtils::~ThreadUtils() {
}

void ThreadUtils::sleep(int64_t millis) {
    if (millis <= INT64_C(0)) {
        return;
    }
    if (millis % INT64_C(10) == INT64_C(0)) {
        sleepUninterruptibly(millis - INT64_C(1));
        sleepUninterruptibly(INT64_C(1));
    } else {
        sleepUninterruptibly(millis);
    }
}

void ThreadUtils::sleepUninterruptibly(int64_t millis) {
    try {
        jext::java_lang_Thread::sleep(millis);
    } catch (const jvm::InterruptedException&) {
    }
}

} // namespace rt4
