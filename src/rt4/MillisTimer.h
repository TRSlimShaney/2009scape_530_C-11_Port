#ifndef RT4_MILLISTIMER_H
#define RT4_MILLISTIMER_H

#include "jvm/jvm.h"
#include "rt4/Timer.h"

namespace rt4 {

class MillisTimer : public Timer {
public:
    int sampleIndex{};
    jvm::JArray<int64_t> sampleTimes;
    int tickRate = 256;
    int sleepTime = 1;
    int tickAccumulator = 0;
    int64_t currentTime{};

    MillisTimer();
    virtual ~MillisTimer();

    virtual void reset() override;
    virtual int sleep(int minSleep, int maxSleep) override;
    virtual int count(int minSleep, int maxSleep) override;
};

} // namespace rt4

#endif
