#include "core/ReferenceNodeFactory.h"

#include "core/ReferenceNode.h"
#include "core/SoftReferenceNodeFactory.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<ReferenceNodeFactory> ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY;

ReferenceNodeFactory::ReferenceNodeFactory() {
}

ReferenceNodeFactory::~ReferenceNodeFactory() {
}

Ref<ReferenceNodeFactory> ReferenceNodeFactory::createSoftReferenceNodeFactory() {
    try {
        return jnew<SoftReferenceNodeFactory>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}

void ReferenceNodeFactory::clinit() {
    SOFT_REFERENCE_NODE_FACTORY = createSoftReferenceNodeFactory();
}

} // namespace rt4
