// rt4/InvType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/InvType.h"

#include "rt4/Buffer.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- InvType ---------------------------------------------------------------

InvType::InvType() {
}

InvType::~InvType() {
}

// client!md.a (Lclient!wa;I)V
void InvType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(buffer, opcode);
    }
}

// client!md.a (Lclient!wa;IZ)V
void InvType::decode(jvm::Ref<Buffer> buffer, jint opcode) {
    if (opcode == 2) {
        this->size = buffer->g2();
    }
}


} // namespace rt4
