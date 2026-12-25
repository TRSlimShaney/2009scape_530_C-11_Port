#ifndef RT4_TIMER_H
#define RT4_TIMER_H

#include "jvm/jvm.h"

namespace rt4 {

class Timer : public jvm::JObject {  // Java abstract class
public:
    Timer();
    virtual ~Timer();

    static jvm::Ref<Timer> create();
    virtual int sleep(int minSleep, int tickInterval) = 0;
    virtual void reset() = 0;
    virtual int count(int minSleep, int tickInterval) = 0;
};

} // namespace rt4

#endif
