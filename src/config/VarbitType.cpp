#include "config/VarbitType.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void VarbitType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        baseVar = buffer.g2();
        startBit = buffer.g1();
        endBit = buffer.g1();
    }
}

} // namespace rt4
