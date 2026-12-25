#ifndef RT4_INTNODE_H
#define RT4_INTNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class IntNode : public Node {
public:
    int value{};

    IntNode();
    explicit IntNode(int value);
    virtual ~IntNode();

};

} // namespace rt4

#endif
