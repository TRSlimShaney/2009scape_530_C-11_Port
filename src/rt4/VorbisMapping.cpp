#include "rt4/VorbisMapping.h"

#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

VorbisMapping::VorbisMapping() {
    VorbisSound::readBits(16);
    submaps = VorbisSound::readBit() == 0 ? 1 : VorbisSound::readBits(4) + 1;
    if (VorbisSound::readBit() != 0) {
        VorbisSound::readBits(8);
    }
    VorbisSound::readBits(2);
    if (submaps > 1) {
        mux = VorbisSound::readBits(4);
    }
    submapFloor = jvm::JArray<int>(submaps);
    submapResidue = jvm::JArray<int>(submaps);
    for (int i = 0; i < submaps; i++) {
        VorbisSound::readBits(8);
        submapFloor[i] = VorbisSound::readBits(8);
        submapResidue[i] = VorbisSound::readBits(8);
    }
}

VorbisMapping::~VorbisMapping() {
}

} // namespace rt4
