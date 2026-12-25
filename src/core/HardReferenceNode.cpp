#include "core/HardReferenceNode.h"

#include "core/ReferenceNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

HardReferenceNode::HardReferenceNode(Ref<jvm::JObject> referent) {
    this->referent = referent;
}

HardReferenceNode::~HardReferenceNode() = default;

Ref<jvm::JObject> HardReferenceNode::get() {
    return referent;
}

bool HardReferenceNode::isSoft() {
    return false;
}

} // namespace rt4
