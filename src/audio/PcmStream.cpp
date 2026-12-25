#include "audio/PcmStream.h"

#include "audio/Sound.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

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
