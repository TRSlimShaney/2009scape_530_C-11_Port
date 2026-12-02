// rt4/VorbisMapping.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VorbisMapping.h"

#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VorbisMapping ---------------------------------------------------------

// client!uk.<init> ()V
VorbisMapping::VorbisMapping() {
    VorbisSound::readBits(16);
    this->submaps = VorbisSound::readBit() == 0 ? 1 : VorbisSound::readBits(4) + 1;
    if (VorbisSound::readBit() != 0) {
        VorbisSound::readBits(8);
    }
    VorbisSound::readBits(2);
    if (this->submaps > 1) {
        this->mux = VorbisSound::readBits(4);
    }
    this->submapFloor = jvm::JArray<jint>(this->submaps);
    this->submapResidue = jvm::JArray<jint>(this->submaps);
    for (jint i = 0; i < this->submaps; i++) {
        VorbisSound::readBits(8);
        this->submapFloor[i] = VorbisSound::readBits(8);
        this->submapResidue[i] = VorbisSound::readBits(8);
    }
}

VorbisMapping::~VorbisMapping() {
}


} // namespace rt4
