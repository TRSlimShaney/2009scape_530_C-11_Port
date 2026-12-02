// rt4/LongNode.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LongNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LongNode --------------------------------------------------------------

// client!eb.<init> (J)V
LongNode::LongNode(jlong value) {
    this->value = value;
}

LongNode::~LongNode() {
}


} // namespace rt4
