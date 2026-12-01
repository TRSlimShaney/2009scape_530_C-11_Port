// rt4/SoftReferenceNode.java -> C++11. Hand-ported.
#include "rt4/SoftReferenceNode.h"

#include "rt4/ReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftReferenceNode -----------------------------------------------------

// client!qd.<init> (Ljava/lang/Object;)V
SoftReferenceNode::SoftReferenceNode(jvm::Ref<jvm::JObject> referent) {
    // new SoftReference(referent): held strongly (PORTING_PLAN 4.3)
    this->reference = referent;
}

SoftReferenceNode::~SoftReferenceNode() {
}

// client!qd.a (Z)Ljava/lang/Object;
jvm::Ref<jvm::JObject> SoftReferenceNode::get() {
    return this->reference;
}

// client!qd.e (I)Z
jboolean SoftReferenceNode::isSoft() {
    return true;
}


} // namespace rt4
