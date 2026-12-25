#include "rt4/VarpType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

VarpType::VarpType() {
}

VarpType::~VarpType() {
}

void VarpType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(buffer, opcode);
    }
}

void VarpType::decode(jvm::Ref<Buffer> buffer, int opcode) {
    if (opcode == 5) {
        clientCode = buffer->g2();
    }
}

} // namespace rt4
