#ifndef RT4_MIDITRACKSTATE_H
#define RT4_MIDITRACKSTATE_H

#include "jvm/jvm.h"

namespace rt4 {

class MidiTrackState : public jvm::JObject {
public:
    int sustainRate{};
    jvm::JArray<int8_t> attackEnvelope;
    int vibratoDepth{};
    int attackRate{};
    int vibratoDelay{};
    int releaseRate{};
    jvm::JArray<int8_t> releaseEnvelope;
    int vibratoSpeed{};
    int decayRate{};

    MidiTrackState();
    virtual ~MidiTrackState();

};

} // namespace rt4

#endif
