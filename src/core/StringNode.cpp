#include "core/StringNode.h"

#include "core/Text.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

StringNode::StringNode() = default;

StringNode::StringNode(Text value) {
    this->value = value;
}

StringNode::~StringNode() = default;

} // namespace rt4
