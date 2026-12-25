#ifndef RT4_MIDITRACKSTATE_H
#define RT4_MIDITRACKSTATE_H

#include "jvm/jvm.h"

namespace rt4 {

class MidiTrackState : public Object {
public:
    int sustainRate{};
    Array<int8_t> attackEnvelope;
    int vibratoDepth{};
    int attackRate{};
    int vibratoDelay{};
    int releaseRate{};
    Array<int8_t> releaseEnvelope;
    int vibratoSpeed{};
    int decayRate{};
};

} // namespace rt4

#endif
