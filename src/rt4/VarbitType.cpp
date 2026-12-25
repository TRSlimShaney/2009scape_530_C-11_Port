#include "rt4/VarbitType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

VarbitType::VarbitType() {
}

VarbitType::~VarbitType() {
}

void VarbitType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void VarbitType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == 1) {
        baseVar = buffer->g2();
        startBit = buffer->g1();
        endBit = buffer->g1();
    }
}

} // namespace rt4
