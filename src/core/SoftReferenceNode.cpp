#include "core/SoftReferenceNode.h"

#include "core/ReferenceNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SoftReferenceNode::SoftReferenceNode(Ref<jvm::JObject> referent) {
    // new SoftReference(referent): held strongly (PORTING_PLAN 4.3)
    reference = referent;
}

SoftReferenceNode::~SoftReferenceNode() = default;

Ref<jvm::JObject> SoftReferenceNode::get() {
    return reference;
}

bool SoftReferenceNode::isSoft() {
    return true;
}

} // namespace rt4
