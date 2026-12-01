// rt4/ParamType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ParamType.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ParamType -------------------------------------------------------------

ParamType::ParamType() {
}

ParamType::~ParamType() {
}

// client!hn.a (ILclient!wa;)V
void ParamType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buffer);
    }
}

// client!hn.a (ILclient!wa;I)V
void ParamType::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 1) {
        this->type = buffer->g1();
    } else if (opcode == 2) {
        this->defaultInt = buffer->g4();
    } else if (opcode == 5) {
        this->defaultString = buffer->gjstr();
    }
}

// client!hn.f (I)Z
jboolean ParamType::isString() {
    return this->type == 115;
}


} // namespace rt4
