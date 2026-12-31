#ifndef RT4_PCMSOUND_H
#define RT4_PCMSOUND_H

#include <cstdint>

#include "core/Array.h"
#include "core/Object.h"

namespace rt4 {

class MediaFiles;

// A sampled sound: signed 8-bit samples, of which those from start up to end can be played in a loop.
class PcmSound : public Object {
public:
    const int rate;  // samples a second
    const Array<int8_t> samples;
    const int start, end;
    const bool pingPongLoop;  // the loop is played back and forth
    int voices = 0;           // how many streams play it, while the audio channel chooses which are heard

    PcmSound(int rate, const Array<int8_t>& samples, int start, int end, bool pingPongLoop = false)
        : rate(rate), samples(samples), start(start), end(end), pingPongLoop(pingPongLoop) {}

    // Not in the original: as it is kept in MediaFiles, with a number to go with it; null if it isn't.
    static Ref<PcmSound> read(MediaFiles& media, int kind, int id, int source, int& extra);
    void keep(MediaFiles& media, int kind, int id, int source, int extra) const;
};

} // namespace rt4

#endif
