#ifndef RT4_PCMSTREAM_H
#define RT4_PCMSTREAM_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Sound;

class PcmStream : public Node {  // Java abstract class
public:
    int effectivePriority{};
    jvm::Ref<Sound> sound;
    jvm::Ref<PcmStream> nextPriorityStream;
    std::atomic<bool> active{true};

    PcmStream();
    virtual ~PcmStream();

    virtual int getActiveChannelCount() = 0;
    void readIfActive(jvm::JArray<int> buffer, int offset, int length);
    virtual jvm::Ref<PcmStream> firstSubStream() = 0;
    virtual int getEffectiveVolume();
    virtual void read(jvm::JArray<int> buffer, int offset, int length) = 0;
    virtual jvm::Ref<PcmStream> nextSubStream() = 0;
    virtual void skip(int length) = 0;
};

} // namespace rt4

#endif
