#ifndef RT4_SECONDARYNODE_H
#define RT4_SECONDARYNODE_H

#include "core/Node.h"
#include "core/Object.h"

namespace rt4 {

class SecondaryNode : public Node {
public:
    SecondaryNode* secondaryPrev = nullptr;  // raw, like Node::previousNode
    Ref<SecondaryNode> secondaryNext;

    SecondaryNode();
    virtual ~SecondaryNode();

    void unlinkSecondary();
};

} // namespace rt4

#endif
