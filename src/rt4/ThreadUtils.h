#ifndef RT4_THREADUTILS_H
#define RT4_THREADUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class ThreadUtils : public jvm::JObject {
public:
    ThreadUtils();
    virtual ~ThreadUtils();

    static void sleep(int64_t millis);
    static void sleepUninterruptibly(int64_t millis);
};

} // namespace rt4

#endif
