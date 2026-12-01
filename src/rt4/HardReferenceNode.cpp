// rt4/HardReferenceNode.java -> C++11. Hand-ported.
#include "rt4/HardReferenceNode.h"

#include "rt4/ReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- HardReferenceNode -----------------------------------------------------

// client!he.<init> (Ljava/lang/Object;)V
HardReferenceNode::HardReferenceNode(jvm::Ref<jvm::JObject> referent) {
    this->referent = referent;
}

HardReferenceNode::~HardReferenceNode() {
}

// client!he.a (Z)Ljava/lang/Object;
jvm::Ref<jvm::JObject> HardReferenceNode::get() {
    return this->referent;
}

// client!he.e (I)Z
jboolean HardReferenceNode::isSoft() {
    return false;
}


} // namespace rt4
