// rt4/ObjStackNode.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ObjStackNode.h"

#include "rt4/ObjStack.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ObjStackNode ----------------------------------------------------------

// client!pa.<init> (Lclient!uj;)V
ObjStackNode::ObjStackNode(jvm::Ref<ObjStack> objStack) {
    this->value = objStack;
}

ObjStackNode::~ObjStackNode() {
}


} // namespace rt4
