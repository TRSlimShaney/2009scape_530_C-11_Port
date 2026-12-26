#include "config/ConfigType.h"

#include "core/Buffer.h"
#include "core/LocalizedText.h"

namespace rt4 {

void ConfigType::decode(Buffer& buffer) {
    while (const int field = buffer.g1()) decodeField(field, buffer);
}

Text ConfigType::readOp(Buffer& buffer) {
    const Text op = buffer.gjstr();
    return op.equalsIgnoreCase(LocalizedText::HIDDEN) ? Text() : op;
}

} // namespace rt4
