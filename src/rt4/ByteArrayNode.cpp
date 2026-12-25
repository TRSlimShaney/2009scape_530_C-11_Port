#include "rt4/ByteArrayNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

ByteArrayNode::ByteArrayNode(JArray<int8_t> value) {
    this->value = value;
}

ByteArrayNode::~ByteArrayNode() {
}

} // namespace rt4
