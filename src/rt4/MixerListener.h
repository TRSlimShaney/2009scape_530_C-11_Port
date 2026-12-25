#ifndef RT4_MIXERLISTENER_H
#define RT4_MIXERLISTENER_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class MixerPcmStream;

class MixerListener : public Node {  // Java abstract class
public:
    int delay{};

    MixerListener();
    virtual ~MixerListener();

    virtual int process(jvm::Ref<MixerPcmStream> stream) = 0;
    virtual void onRemoved() = 0;
};

} // namespace rt4

#endif
