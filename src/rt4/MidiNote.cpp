#include "rt4/MidiNote.h"

#include "rt4/MidiInstrument.h"
#include "rt4/MidiTrackState.h"
#include "rt4/Node.h"
#include "rt4/PcmSound.h"
#include "rt4/SoundPcmStream.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MidiNote::MidiNote() {
}

MidiNote::~MidiNote() {
}

void MidiNote::release() {
    trackState = nullptr;
    sound = nullptr;
    stream = nullptr;
    instrument = nullptr;
}

} // namespace rt4
