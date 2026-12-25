#ifndef RT4_PCMSTREAM_H
#define RT4_PCMSTREAM_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class Sound;

class PcmStream : public Node {  // Java abstract class
public:
    int effectivePriority{};
    Ref<Sound> sound;
    Ref<PcmStream> nextPriorityStream;
    std::atomic<bool> active{true};

    PcmStream();
    virtual ~PcmStream();

    virtual int getActiveChannelCount() = 0;
    void readIfActive(JArray<int> buffer, int offset, int length);
    virtual Ref<PcmStream> firstSubStream() = 0;
    virtual int getEffectiveVolume();
    virtual void read(JArray<int> buffer, int offset, int length) = 0;
    virtual Ref<PcmStream> nextSubStream() = 0;
    virtual void skip(int length) = 0;
};

} // namespace rt4

#endif
