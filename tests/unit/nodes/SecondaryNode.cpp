#include "SecondaryNode.h"

#include "Node.h"
#include "core/Object.h"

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
