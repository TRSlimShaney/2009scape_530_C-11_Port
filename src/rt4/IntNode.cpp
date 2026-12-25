#include "rt4/IntNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

IntNode::IntNode() {
}

IntNode::IntNode(int value) {
    this->value = value;
}

IntNode::~IntNode() {
}

} // namespace rt4
