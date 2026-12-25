#include "core/ByteArrayNodeSecondary.h"

#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ByteArrayNodeSecondary::ByteArrayNodeSecondary(JArray<int8_t> value) {
    this->value = value;
}

} // namespace rt4
