#include "config/ParamType.h"

#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ParamType::ParamType() = default;
ParamType::~ParamType() = default;

void ParamType::decode(Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer);
    }
}

void ParamType::decode(int opcode, Ref<Buffer> buffer) {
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
