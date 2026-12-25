#include "rt4/ReferenceNodeFactory.h"

#include "rt4/ReferenceNode.h"
#include "rt4/SoftReferenceNodeFactory.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<ReferenceNodeFactory> ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY;

ReferenceNodeFactory::ReferenceNodeFactory() {
}

ReferenceNodeFactory::~ReferenceNodeFactory() {
}

jvm::Ref<ReferenceNodeFactory> ReferenceNodeFactory::createSoftReferenceNodeFactory() {
    try {
        return jnew<SoftReferenceNodeFactory>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}

// static initializers, in Java's textual order
void ReferenceNodeFactory::clinit() {
    SOFT_REFERENCE_NODE_FACTORY = createSoftReferenceNodeFactory();
}

} // namespace rt4
