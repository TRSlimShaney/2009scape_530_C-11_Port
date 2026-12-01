// rt4/SecondaryNode.java -> C++11. Hand-ported.
#include "rt4/SecondaryNode.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SecondaryNode ---------------------------------------------------------

SecondaryNode::SecondaryNode() {
}

SecondaryNode::~SecondaryNode() {
}

// client!rg.e (B)V
void SecondaryNode::unlinkSecondary() {
    if (this->secondaryPrev != nullptr) {
        Ref<SecondaryNode> self(this);
        this->secondaryPrev->secondaryNext = this->secondaryNext;
        this->secondaryNext->secondaryPrev = this->secondaryPrev;
        this->secondaryNext = nullptr;
        this->secondaryPrev = nullptr;
    }
}


} // namespace rt4
