#include "config/StructType.h"

#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "core/Text.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

StructType::StructType() = default;
StructType::~StructType() = default;

void StructType::decodeField(int field, Buffer& buffer) {
    if (field == 249) params.decode(buffer);
}

} // namespace rt4
