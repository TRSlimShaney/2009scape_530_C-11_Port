// rt4/IntNode.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/IntNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IntNode ---------------------------------------------------------------

// client!ka.<init> ()V
IntNode::IntNode() {
}

// client!ka.<init> (I)V
IntNode::IntNode(jint value) {
    this->value = value;
}

IntNode::~IntNode() {
}


} // namespace rt4
