#ifndef RT4_SECONDARYNODE_H
#define RT4_SECONDARYNODE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class SecondaryNode : public Node {
public:
    int64_t secondaryKey{};
    SecondaryNode* secondaryPrev = nullptr;  // raw, like Node::previousNode
    Ref<SecondaryNode> secondaryNext;

    SecondaryNode();
    virtual ~SecondaryNode();

    void unlinkSecondary();
};

} // namespace rt4

#endif
