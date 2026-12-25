#include "rt4/HardReferenceNode.h"

#include "rt4/ReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

HardReferenceNode::HardReferenceNode(Ref<jvm::JObject> referent) {
    this->referent = referent;
}

HardReferenceNode::~HardReferenceNode() {
}

Ref<jvm::JObject> HardReferenceNode::get() {
    return referent;
}

bool HardReferenceNode::isSoft() {
    return false;
}

} // namespace rt4
