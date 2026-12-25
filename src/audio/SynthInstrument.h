#ifndef RT4_SYNTHINSTRUMENT_H
#define RT4_SYNTHINSTRUMENT_H

#include <vector>

#include "audio/SynthEnvelope.h"
#include "audio/SynthFilter.h"

namespace rt4 {

class Buffer;

// One tone of a sound effect: up to ten oscillators, whose pitch and volume change over time, then
// a gate, an echo and a filter.
class SynthInstrument {
public:
    int start;   // milliseconds
    int length;  // milliseconds

    explicit SynthInstrument(Buffer& data);

    std::vector<int> play(int sampleCount);  // 16-bit samples

private:
    // A pair of envelopes that is there or not
    struct Modulation {
        bool present = false;
        SynthEnvelope rate, depth;

        void decode(Buffer& data);
        void reset();
    };
    struct Harmonic {
        int volume;     // percent
        int semitones;  // in tenths
        int delay;      // milliseconds
    };

    void addTones(std::vector<int>& samples, double samplesPerMilli);
    void applyGate(std::vector<int>& samples);
    void applyFilter(std::vector<int>& samples);

    SynthEnvelope pitch_, volume_;
    Modulation vibrato_, tremolo_;
    Modulation gate_;  // rate: while it is closed; depth: while it is open
    std::vector<Harmonic> harmonics_;
    int echoDelay_;   // milliseconds
    int echoVolume_;  // percent
    SynthFilter filter_;
    SynthEnvelope filterEnvelope_;
};

} // namespace rt4

#endif
