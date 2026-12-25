#include "config/InvType.h"

#include "core/Buffer.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void InvType::decodeField(int field, Buffer& buffer) {
    if (field == 2) {
        size = buffer.g2();
    }
}

} // namespace rt4
