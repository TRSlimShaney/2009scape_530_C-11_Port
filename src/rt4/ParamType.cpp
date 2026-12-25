#include "rt4/ParamType.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

ParamType::ParamType() {
}

ParamType::~ParamType() {
}

void ParamType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer);
    }
}

void ParamType::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 1) {
        type = buffer->g1();
    } else if (opcode == 2) {
        defaultInt = buffer->g4();
    } else if (opcode == 5) {
        defaultString = buffer->gjstr();
    }
}

bool ParamType::isString() {
    return type == 115;
}

} // namespace rt4
