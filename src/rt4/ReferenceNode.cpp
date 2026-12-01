// rt4/ReferenceNode.java -> C++11. Hand-ported.
#include "rt4/ReferenceNode.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ReferenceNode ---------------------------------------------------------

// client!gf.<init> ()V
ReferenceNode::ReferenceNode() {
}

ReferenceNode::~ReferenceNode() {
}


} // namespace rt4
