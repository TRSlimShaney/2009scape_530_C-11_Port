#include "config/VarpType.h"

#include "core/Buffer.h"
#include "jvm/jvm.h"

namespace rt4 {

void VarpType::decodeField(int field, Buffer& buffer) {
    if (field == 5) {
        clientCode = buffer.g2();
    }
}

} // namespace rt4
