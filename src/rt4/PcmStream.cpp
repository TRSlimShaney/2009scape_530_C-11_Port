// rt4/PcmStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PcmStream.h"

#include "rt4/Node.h"
#include "rt4/Sound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PcmStream -------------------------------------------------------------

PcmStream::PcmStream() {
}

PcmStream::~PcmStream() {
}

// client!qb.a ([III)V
void PcmStream::readIfActive(jvm::JArray<jint> buffer, jint offset, jint length) {
    if (this->active) {
        this->read(buffer, offset, length);
    } else {
        this->skip(length);
    }
}

// client!qb.c ()I
jint PcmStream::getEffectiveVolume() {
    return 255;
}


} // namespace rt4
