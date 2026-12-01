// rt4/ReferenceNodeFactory.java -> C++11. Hand-ported.
#include "rt4/ReferenceNodeFactory.h"

#include "rt4/ReferenceNode.h"
#include "rt4/SoftReferenceNodeFactory.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ReferenceNodeFactory --------------------------------------------------

jvm::Ref<ReferenceNodeFactory> ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY;

ReferenceNodeFactory::ReferenceNodeFactory() {
}

ReferenceNodeFactory::~ReferenceNodeFactory() {
}

// client!dh.b (I)Lclient!q;
jvm::Ref<ReferenceNodeFactory> ReferenceNodeFactory::createSoftReferenceNodeFactory() {
    try {
        return jnew<SoftReferenceNodeFactory>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}

// static initializers, in Java's textual order
void ReferenceNodeFactory::clinit() {
    SOFT_REFERENCE_NODE_FACTORY = ReferenceNodeFactory::createSoftReferenceNodeFactory();
}


} // namespace rt4
