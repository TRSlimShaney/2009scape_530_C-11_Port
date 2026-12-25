#include "core/SoftReferenceNodeFactory.h"

#include "core/ReferenceNode.h"
#include "core/ReferenceNodeFactory.h"
#include "core/SoftReferenceNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<ReferenceNode> SoftReferenceNodeFactory::create(Ref<ReferenceNode> node) {
    return jnew<SoftReferenceNode>(node->get());
}

} // namespace rt4
