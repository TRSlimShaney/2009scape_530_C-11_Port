#ifndef RT4_MIDINOTESTREAM_H
#define RT4_MIDINOTESTREAM_H

#include "jvm/jvm.h"
#include "audio/PcmStream.h"

namespace rt4 {

template <typename T> class LinkedList;
class MidiNote;
class MidiPcmStream;
class MixerPcmStream;

class MidiNoteStream : public PcmStream {
public:
    Ref<LinkedList<MidiNote>> notes;
    Ref<MixerPcmStream> mixer;
    Ref<MidiPcmStream> parent;

    explicit MidiNoteStream(Ref<MidiPcmStream> parent);
    virtual ~MidiNoteStream();

    using PcmStream::skip;
    virtual Ref<PcmStream> nextSubStream() override;
    virtual Ref<PcmStream> firstSubStream() override;
    void skip(Ref<MidiNote> instrument, int len);
    virtual int getActiveChannelCount() override;
    virtual void skip(int len) override;
    virtual void read(JArray<int> buf, int offset, int len) override;
    void readNoteWithRetrigger(JArray<int> buf, Ref<MidiNote> note, int offset, int len, int end);
};

} // namespace rt4

#endif
