// rt4/VarpType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VarpType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VarpType --------------------------------------------------------------

VarpType::VarpType() {
}

VarpType::~VarpType() {
}

// client!eh.a (ILclient!wa;)V
void VarpType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!eh.a (Lclient!wa;BI)V
void VarpType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 5) {
        this->clientCode = buffer->g2();
    }
}


} // namespace rt4
