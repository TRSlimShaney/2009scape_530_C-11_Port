#ifndef RT4_MIDIINSTRUMENT_H
#define RT4_MIDIINSTRUMENT_H

#include <array>
#include <cstdint>
#include <vector>

#include "audio/PcmSound.h"
#include "core/Array.h"

namespace rt4 {

class Js5;
class SoundBank;

// How a note develops while its key is held, and after. A curve is a list of points: the time in
// 256ths of a unit that a rate can stretch or shrink with the pitch, then the volume at that time (64: full).
struct MidiEnvelope {
    std::vector<int8_t> attack;   // from the start of the note
    std::vector<int8_t> release;  // from the moment the key goes up; without one the note goes on
    int attackRate = 0, releaseRate = 0;
    int decay = 0, decayRate = 0;  // the volume falls by half again and again
    int vibratoSpeed = 0, vibratoDepth = 0, vibratoDelay = 0;
};

class MidiInstrument : public Object {
public:
    struct Key {
        int soundId = 0;  // plus one; 0 for none, or once the sound is there
        Ref<PcmSound> sound;
        const MidiEnvelope* envelope = nullptr;
        int8_t exclusiveGroup = 0;  // a note silences the one before it in the same group; negative: in none
        int8_t volume = 0;
        uint8_t pan = 0;           // 0 (left) to 128
        int16_t pitch = 0;         // of the sound, in 256ths of a semitone; the highest bit is set if it plays in a loop

        bool isLooped() const { return pitch < 0; }
    };

    std::array<Key, 128> keys;
    int volume = 0;

    explicit MidiInstrument(const Array<int8_t>& data);
    static Ref<MidiInstrument> load(const Ref<Js5>& archive, int id);  // null while it is being downloaded

    // Gets the sounds of the keys that are used. Returns false as long as some are missing.
    bool loadSounds(SoundBank& sounds, const std::array<bool, 128>& used, int& budget);

private:
    std::vector<MidiEnvelope> envelopes_;
};

} // namespace rt4

#endif
