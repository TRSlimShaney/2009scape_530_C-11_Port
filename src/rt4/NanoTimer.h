#ifndef RT4_NANOTIMER_H
#define RT4_NANOTIMER_H

#include "jvm/jvm.h"
#include "rt4/Timer.h"

namespace rt4 {

class NanoTimer : public Timer {
public:
    int64_t nextTickNano{};  // initializer not ported

    NanoTimer();
    virtual ~NanoTimer();

    virtual void reset() override;
    virtual int sleep(int minSleep, int tickInterval) override;
    virtual int count(int minSleep, int tickInterval) override;
};

} // namespace rt4

#endif
