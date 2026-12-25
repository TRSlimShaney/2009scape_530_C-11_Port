#include "rt4/LongNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

LongNode::LongNode(int64_t value) {
    this->value = value;
}

LongNode::~LongNode() {
}

} // namespace rt4
