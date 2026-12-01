// rt4/VarbitType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VarbitType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VarbitType ------------------------------------------------------------

VarbitType::VarbitType() {
}

VarbitType::~VarbitType() {
}

// client!kk.a (Lclient!wa;I)V
void VarbitType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!kk.a (Lclient!wa;II)V
void VarbitType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 1) {
        this->baseVar = buffer->g2();
        this->startBit = buffer->g1();
        this->endBit = buffer->g1();
    }
}


} // namespace rt4
