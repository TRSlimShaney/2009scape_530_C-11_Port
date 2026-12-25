#ifndef RT4_MIDIINSTRUMENT_H
#define RT4_MIDIINSTRUMENT_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Js5;
class MidiTrackState;
class PcmSound;
class SoundBank;

class MidiInstrument : public Node {
public:
    jvm::JArray<int8_t> notePan;
    jvm::JArray<int> soundLookup;
    int volumeMultiplier{};
    jvm::JArray<int8_t> noteExclusiveGroup;
    jvm::JArray<int8_t> noteVolume;
    jvm::JArray<jvm::Ref<PcmSound> > sounds;
    jvm::JArray<int16_t> notePitchOffset;
    jvm::JArray<jvm::Ref<MidiTrackState> > trackStates;

    explicit MidiInstrument(jvm::JArray<int8_t> data);
    virtual ~MidiInstrument();

    static int floorDiv(int numerator, int denominator);
    static jvm::Ref<MidiInstrument> loadInstrument(jvm::Ref<Js5> js5, int fileId);
    void freeSoundTable();
    bool resolveSounds(jvm::JArray<int> pendingIds, jvm::Ref<SoundBank> soundBank, jvm::JArray<int8_t> filter);
};

} // namespace rt4

#endif
