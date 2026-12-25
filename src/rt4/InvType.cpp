#include "rt4/InvType.h"

#include "rt4/Buffer.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

InvType::InvType() {
}

InvType::~InvType() {
}

void InvType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void InvType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == 2) {
        size = buffer->g2();
    }
}

} // namespace rt4
