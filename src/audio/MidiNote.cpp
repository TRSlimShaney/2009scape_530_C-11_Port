#include "audio/MidiNote.h"

#include "audio/MidiInstrument.h"
#include "audio/MidiTrackState.h"
#include "audio/PcmSound.h"
#include "audio/SoundPcmStream.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

MidiNote::MidiNote() = default;
MidiNote::~MidiNote() = default;

void MidiNote::release() {
    trackState = nullptr;
    sound = nullptr;
    stream = nullptr;
    instrument = nullptr;
}

} // namespace rt4
