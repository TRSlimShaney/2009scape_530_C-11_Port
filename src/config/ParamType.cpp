#include "config/ParamType.h"

#include "core/Buffer.h"
#include "core/Text.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ParamType::ParamType() = default;
ParamType::~ParamType() = default;

void ParamType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        type = buffer.g1();
    } else if (field == 2) {
        defaultInt = buffer.g4();
    } else if (field == 5) {
        defaultString = buffer.gjstr();
    }
}

bool ParamType::isString() {
    return type == 115;
}

} // namespace rt4
