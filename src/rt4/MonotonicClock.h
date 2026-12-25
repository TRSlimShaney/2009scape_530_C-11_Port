#ifndef RT4_MONOTONICCLOCK_H
#define RT4_MONOTONICCLOCK_H

#include "jvm/jvm.h"

namespace rt4 {

class MonotonicClock : public jvm::JObject {
public:
    static int64_t leapMillis;
    static int64_t previous;

    MonotonicClock();
    virtual ~MonotonicClock();

    static int64_t currentTimeMillis();  // synchronized
    static jvm::Monitor classMonitor;  // static synchronized methods
};

} // namespace rt4

#endif
