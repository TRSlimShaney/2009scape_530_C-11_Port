#include "rt4/VarbitType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

VarbitType::VarbitType() {
}

VarbitType::~VarbitType() {
}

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
