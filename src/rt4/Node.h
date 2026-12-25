#ifndef RT4_NODE_H
#define RT4_NODE_H

#include "jvm/jvm.h"

namespace rt4 {

class Node : public jvm::JObject {
public:
    int64_t key{};
    jvm::Ref<Node> nextNode;  // owns the next node of the ring
    Node* previousNode = nullptr;  // raw: breaks the ring's reference cycle (PORTING_PLAN 4.3)

    Node();
    virtual ~Node();

    bool isLinked();
    void unlink();
};

} // namespace rt4

#endif
