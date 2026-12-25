#ifndef RT4_MIDINOTE_H
#define RT4_MIDINOTE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class MidiInstrument;
class MidiTrackState;
class PcmSound;
class SoundPcmStream;

class MidiNote : public Node {
public:
    int attackEnvelopeIndex{};
    int pitchModifier{};
    int pan{};
    Ref<MidiTrackState> trackState;
    int releaseTimer{};
    Ref<SoundPcmStream> stream;
    int vibratoPhase{};
    Ref<PcmSound> sound;
    int basePitch{};
    int attackEnvelopePos{};
    int retriggerDelay{};
    int volumeGain{};
    int channel{};
    int tickCount{};
    int portamentoPos{};
    int exclusiveGroup{};
    int releaseEnvelopeIndex{};
    int noteKey{};
    int pitchDelta{};
    int sustainTimer{};
    Ref<MidiInstrument> instrument;

    MidiNote();
    virtual ~MidiNote();

    void release();
};

} // namespace rt4

#endif
