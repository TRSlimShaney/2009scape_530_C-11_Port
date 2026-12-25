#include "core/ByteArrayNode.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ByteArrayNode::ByteArrayNode(Array<int8_t> value) {
    this->value = value;
}

} // namespace rt4
