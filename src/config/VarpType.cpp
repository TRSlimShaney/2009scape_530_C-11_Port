#include "config/VarpType.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void VarpType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void VarpType::decode(Ref<Buffer> buffer, int opcode) {
    if (opcode == 5) {
        clientCode = buffer->g2();
    }
}

} // namespace rt4
