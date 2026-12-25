#ifndef RT4_MIDIINSTRUMENT_H
#define RT4_MIDIINSTRUMENT_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class Js5;
class MidiTrackState;
class PcmSound;
class SoundBank;

class MidiInstrument : public Node {
public:
    JArray<int8_t> notePan;
    JArray<int> soundLookup;
    int volumeMultiplier{};
    JArray<int8_t> noteExclusiveGroup;
    JArray<int8_t> noteVolume;
    JArray<Ref<PcmSound>> sounds;
    JArray<int16_t> notePitchOffset;
    JArray<Ref<MidiTrackState>> trackStates;

    explicit MidiInstrument(JArray<int8_t> data);
    virtual ~MidiInstrument();

    static int floorDiv(int numerator, int denominator);
    static Ref<MidiInstrument> loadInstrument(Ref<Js5> js5, int fileId);
    void freeSoundTable();
    bool resolveSounds(JArray<int> pendingIds, Ref<SoundBank> soundBank, JArray<int8_t> filter);
};

} // namespace rt4

#endif
