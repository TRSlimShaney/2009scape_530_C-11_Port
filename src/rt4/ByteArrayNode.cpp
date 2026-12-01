// rt4/ByteArrayNode.java -> C++11. Hand-ported.
#include "rt4/ByteArrayNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ByteArrayNode ---------------------------------------------------------

// client!ea.<init> ([B)V
ByteArrayNode::ByteArrayNode(jvm::JArray<jbyte> value) {
    this->value = value;
}

ByteArrayNode::~ByteArrayNode() {
}


} // namespace rt4
