#include "rt4/SoftReferenceNode.h"

#include "rt4/ReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SoftReferenceNode::SoftReferenceNode(jvm::Ref<jvm::JObject> referent) {
    // new SoftReference(referent): held strongly (PORTING_PLAN 4.3)
    reference = referent;
}

SoftReferenceNode::~SoftReferenceNode() {
}

jvm::Ref<jvm::JObject> SoftReferenceNode::get() {
    return reference;
}

bool SoftReferenceNode::isSoft() {
    return true;
}

} // namespace rt4
