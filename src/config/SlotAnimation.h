#ifndef RT4_SLOTANIMATION_H
#define RT4_SLOTANIMATION_H

#include "jvm/jvm.h"

namespace rt4 {

class SlotAnimation : public Object {
public:
    int seqId{};
    int nextFrame{};
    int currentFrame{};
    int replayCount{};
    int delayClock{};
    int startDelay{};
};

} // namespace rt4

#endif
