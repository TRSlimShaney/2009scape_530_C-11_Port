#include "rt4/PcmStream.h"

#include "rt4/Node.h"
#include "rt4/Sound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

PcmStream::PcmStream() {
}

PcmStream::~PcmStream() {
}

void PcmStream::readIfActive(JArray<int> buffer, int offset, int length) {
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
