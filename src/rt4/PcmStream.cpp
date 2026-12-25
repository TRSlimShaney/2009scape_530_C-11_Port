#include "rt4/PcmStream.h"

#include "rt4/Node.h"
#include "rt4/Sound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

PcmStream::PcmStream() {
}

PcmStream::~PcmStream() {
}

void PcmStream::readIfActive(jvm::JArray<int> buffer, int offset, int length) {
    if (active) {
        read(buffer, offset, length);
    } else {
        skip(length);
    }
}

int PcmStream::getEffectiveVolume() {
    return 255;
}

} // namespace rt4
