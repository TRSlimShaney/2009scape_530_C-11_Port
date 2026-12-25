#include "config/InvType.h"

#include "core/Buffer.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void InvType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void InvType::decode(Ref<Buffer> buffer, int opcode) {
    if (opcode == 2) {
        size = buffer->g2();
    }
}

} // namespace rt4
