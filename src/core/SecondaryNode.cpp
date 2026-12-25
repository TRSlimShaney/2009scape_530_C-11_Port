#include "core/SecondaryNode.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SecondaryNode::SecondaryNode() = default;
SecondaryNode::~SecondaryNode() = default;

void SecondaryNode::unlinkSecondary() {
    if (secondaryPrev != nullptr) {
        Ref<SecondaryNode> self(this);
        secondaryPrev->secondaryNext = secondaryNext;
        secondaryNext->secondaryPrev = secondaryPrev;
        secondaryNext = nullptr;
        secondaryPrev = nullptr;
    }
}

} // namespace rt4
