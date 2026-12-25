#ifndef RT4_MIDINOTESTREAM_H
#define RT4_MIDINOTESTREAM_H

#include "jvm/jvm.h"
#include "rt4/PcmStream.h"

namespace rt4 {

class LinkedList;
class MidiNote;
class MidiPcmStream;
class MixerPcmStream;

class MidiNoteStream : public PcmStream {
public:
    jvm::Ref<LinkedList> notes;
    jvm::Ref<MixerPcmStream> mixer;
    jvm::Ref<MidiPcmStream> parent;

    explicit MidiNoteStream(jvm::Ref<MidiPcmStream> parent);
    virtual ~MidiNoteStream();

    using PcmStream::skip;
    virtual jvm::Ref<PcmStream> nextSubStream() override;
    virtual jvm::Ref<PcmStream> firstSubStream() override;
    void skip(jvm::Ref<MidiNote> instrument, int len);
    virtual int getActiveChannelCount() override;
    virtual void skip(int len) override;
    virtual void read(jvm::JArray<int> buf, int offset, int len) override;
    void readNoteWithRetrigger(jvm::JArray<int> buf, jvm::Ref<MidiNote> note, int offset, int len, int end);
};

} // namespace rt4

#endif
