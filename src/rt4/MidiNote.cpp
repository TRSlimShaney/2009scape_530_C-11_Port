// rt4/MidiNote.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MidiNote --------------------------------------------------------------

MidiNote::MidiNote() {
}

MidiNote::~MidiNote() {
}

// client!mf.d (I)V
void MidiNote::release() {
    this->trackState = nullptr;
    this->sound = nullptr;
    this->stream = nullptr;
    this->instrument = nullptr;
}


} // namespace rt4
