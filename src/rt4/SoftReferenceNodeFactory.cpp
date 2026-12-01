// rt4/SoftReferenceNodeFactory.java -> C++11. Hand-ported.
#include "rt4/SoftReferenceNodeFactory.h"

#include "rt4/ReferenceNode.h"
#include "rt4/ReferenceNodeFactory.h"
#include "rt4/SoftReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftReferenceNodeFactory ----------------------------------------------

SoftReferenceNodeFactory::SoftReferenceNodeFactory() {
}

SoftReferenceNodeFactory::~SoftReferenceNodeFactory() {
}

// client!db.a (Lclient!gf;I)Lclient!gf;
jvm::Ref<ReferenceNode> SoftReferenceNodeFactory::create(jvm::Ref<ReferenceNode> node) {
    return jnew<SoftReferenceNode>(node->get());
}


} // namespace rt4
