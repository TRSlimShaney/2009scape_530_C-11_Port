#include "rt4/SoftReferenceNodeFactory.h"

#include "rt4/ReferenceNode.h"
#include "rt4/ReferenceNodeFactory.h"
#include "rt4/SoftReferenceNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

SoftReferenceNodeFactory::SoftReferenceNodeFactory() {
}

SoftReferenceNodeFactory::~SoftReferenceNodeFactory() {
}

Ref<ReferenceNode> SoftReferenceNodeFactory::create(Ref<ReferenceNode> node) {
    return jnew<SoftReferenceNode>(node->get());
}

} // namespace rt4
