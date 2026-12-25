#include "rt4/HardReferenceNode.h"

#include "rt4/ReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

HardReferenceNode::HardReferenceNode(jvm::Ref<jvm::JObject> referent) {
    this->referent = referent;
}

HardReferenceNode::~HardReferenceNode() {
}

jvm::Ref<jvm::JObject> HardReferenceNode::get() {
    return referent;
}

bool HardReferenceNode::isSoft() {
    return false;
}

} // namespace rt4
