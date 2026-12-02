// rt4/ProjAnimNode.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ProjAnimNode.h"

#include "rt4/ProjAnim.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ProjAnimNode ----------------------------------------------------------

// client!ud.<init> (Lclient!ra;)V
ProjAnimNode::ProjAnimNode(jvm::Ref<ProjAnim> value) {
    this->value = value;
}

ProjAnimNode::~ProjAnimNode() {
}


} // namespace rt4
