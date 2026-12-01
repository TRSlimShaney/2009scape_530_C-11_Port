// rt4/SecondaryNode.java -> C++11. Hand-ported.
#ifndef RT4_SECONDARYNODE_H
#define RT4_SECONDARYNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

// client!rg
class SecondaryNode : public Node {  // Java class
public:
    jlong secondaryKey{};  // client!rg.v J
    SecondaryNode* secondaryPrev = nullptr;  // client!rg.w Lclient!rg; raw, like Node::previousNode
    jvm::Ref<SecondaryNode> secondaryNext;  // client!rg.G Lclient!rg;

    SecondaryNode();
    virtual ~SecondaryNode();

    void unlinkSecondary();  // client!rg.e (B)V
};

} // namespace rt4

#endif
