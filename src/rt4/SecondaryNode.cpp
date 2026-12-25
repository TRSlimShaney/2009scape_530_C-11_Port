#include "rt4/SecondaryNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SecondaryNode::SecondaryNode() {
}

SecondaryNode::~SecondaryNode() {
}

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
