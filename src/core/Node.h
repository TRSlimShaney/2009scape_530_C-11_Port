#ifndef RT4_NODE_H
#define RT4_NODE_H

#include <cstdint>

#include "core/Object.h"


namespace rt4 {

class Node : public Object {
public:
    int64_t key{};
    Ref<Node> nextNode;  // owns the next node of the ring
    Node* previousNode = nullptr;  // raw: breaks the ring's reference cycle (PORTING_PLAN 4.3)

    Node();
    virtual ~Node();

    bool isLinked();
    void unlink();
};

} // namespace rt4

#endif
