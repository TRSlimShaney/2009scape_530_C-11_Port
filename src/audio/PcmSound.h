#ifndef RT4_PCMSOUND_H
#define RT4_PCMSOUND_H

#include <algorithm>
#include <cstdint>

#include "audio/PackedSamples.h"
#include "core/Array.h"
#include "core/Object.h"

namespace rt4 {

class MediaFiles;

// A sampled sound: signed 8-bit samples, of which those from start up to end can be played in a loop.
class PcmSound : public Object {
public:
    const int rate;  // samples a second
    const Array<int8_t> samples;  // or packed has them
    const PackedSamples packed;   // not in the original: for the instruments of a console
    const int start, end;
    const bool pingPongLoop;  // the loop is played back and forth
    int16_t startSample = 0, lastSample = 0;  // of the loop, if they are packed
    PackedSamples::Place startPlace;          // before the loop, to go back there: else much before it would have to be unpacked again
    int voices = 0;           // how many streams play it, while the audio channel chooses which are heard

    PcmSound(int rate, const Array<int8_t>& samples, int start, int end, bool pingPongLoop = false)
        : rate(rate), samples(samples), start(start), end(end), pingPongLoop(pingPongLoop) {}
    PcmSound(int rate, const PackedSamples& packed, int start, int end, bool pingPongLoop)
        : rate(rate), packed(packed), start(start), end(end), pingPongLoop(pingPongLoop) {
        if (start < 0 || start >= end || end > packed.length()) return;
        startSample = (int16_t)packed.at(start);
        lastSample = (int16_t)packed.at(end - 1);
        startPlace = packed.placeOf(std::max(start - 1, 0));
    }

    // What a chip has in its memory, from this block of it on (SoundChip)
    const int chipPlace = -1;
    PcmSound(const PcmSound& other, int chipPlace)
        : rate(other.rate), packed(PackedSamples::elsewhere(other.packed.length())), start(other.start), end(other.end), pingPongLoop(false), chipPlace(chipPlace) {}

    int length() const { return packed.isEmpty() ? samples.length() : packed.length(); }
    static bool packsSamples;  // it is to be done, on a console
    Ref<PcmSound> forChip(bool atHalfRate) const;  // whole samples: the loop begins and ends with one of its blocks
    Ref<PcmSound> toPacked() const { return makeRef<PcmSound>(rate, PackedSamples(samples), start, end, pingPongLoop); }

    // Not in the original: as it is kept in MediaFiles, with a number to go with it; null if it isn't.
    static Ref<PcmSound> read(MediaFiles& media, int kind, int id, int source, int& extra);
    void keep(MediaFiles& media, int kind, int id, int source, int extra) const;
};

} // namespace rt4

#endif
