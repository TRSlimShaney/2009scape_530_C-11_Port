#include "config/VarbitType.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void VarbitType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void VarbitType::decode(Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        baseVar = buffer->g2();
        startBit = buffer->g1();
        endBit = buffer->g1();
    }
}

} // namespace rt4
