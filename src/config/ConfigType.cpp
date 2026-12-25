#include "config/ConfigType.h"

#include "core/Buffer.h"

namespace rt4 {

void ConfigType::decode(Buffer& buffer) {
    while (const int field = buffer.g1()) decodeField(field, buffer);
}

} // namespace rt4
