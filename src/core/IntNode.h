#ifndef RT4_INTNODE_H
#define RT4_INTNODE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class IntNode : public Node {
public:
    int value{};

    IntNode() = default;
    explicit IntNode(int value);
};

} // namespace rt4

#endif
