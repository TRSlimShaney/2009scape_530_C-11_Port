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
    Array<int8_t> notePan;
    Array<int> soundLookup;
    int volumeMultiplier{};
    Array<int8_t> noteExclusiveGroup;
    Array<int8_t> noteVolume;
    Array<Ref<PcmSound>> sounds;
    Array<int16_t> notePitchOffset;
    Array<Ref<MidiTrackState>> trackStates;

    explicit MidiInstrument(Array<int8_t> data);
    virtual ~MidiInstrument();

    static int floorDiv(int numerator, int denominator);
    static Ref<MidiInstrument> loadInstrument(Ref<Js5> js5, int fileId);
    void freeSoundTable();
    bool resolveSounds(Array<int> pendingIds, Ref<SoundBank> soundBank, Array<int8_t> filter);
};

} // namespace rt4

#endif
