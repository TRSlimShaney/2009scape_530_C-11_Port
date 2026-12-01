// rt4/StringNode.java -> C++11. Hand-ported.
#include "rt4/StringNode.h"

#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- StringNode ------------------------------------------------------------

// client!sj.<init> ()V
StringNode::StringNode() {
}

// client!sj.<init> (Lclient!na;)V
StringNode::StringNode(jvm::Ref<JagString> value) {
    this->value = value;
}

StringNode::~StringNode() {
}


} // namespace rt4
