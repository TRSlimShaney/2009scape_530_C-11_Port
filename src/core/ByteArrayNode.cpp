#include "core/ByteArrayNode.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ByteArrayNode::ByteArrayNode(JArray<int8_t> value) {
    this->value = value;
}

} // namespace rt4
