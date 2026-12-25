#ifndef RT4_SLOTANIMATION_H
#define RT4_SLOTANIMATION_H

#include "jvm/jvm.h"

namespace rt4 {

class SlotAnimation : public jvm::JObject {
public:
    int seqId{};
    int nextFrame{};
    int currentFrame{};
    int replayCount{};
    int delayClock{};
    int startDelay{};

    SlotAnimation();
    virtual ~SlotAnimation();

};

} // namespace rt4

#endif
