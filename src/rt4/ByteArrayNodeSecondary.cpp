#include "rt4/ByteArrayNodeSecondary.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

ByteArrayNodeSecondary::ByteArrayNodeSecondary(jvm::JArray<int8_t> value) {
    this->value = value;
}

ByteArrayNodeSecondary::~ByteArrayNodeSecondary() {
}

} // namespace rt4
