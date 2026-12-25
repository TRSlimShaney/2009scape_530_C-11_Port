#ifndef RT4_INTNODE_H
#define RT4_INTNODE_H

#include "core/Node.h"

namespace rt4 {

// A number, for a list or a table.
class IntNode : public Node {
public:
    explicit IntNode(int value = 0) : value(value) {}

    int value;
};

} // namespace rt4

#endif
