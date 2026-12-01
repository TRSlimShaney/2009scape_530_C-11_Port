// rt4/Node.java -> C++11. Hand-ported.
#ifndef RT4_NODE_H
#define RT4_NODE_H

#include "jvm/jvm.h"

namespace rt4 {

// client!ab
class Node : public jvm::JObject {  // Java class
public:
    jlong key{};  // client!ab.a J
    jvm::Ref<Node> nextNode;  // client!ab.d Lclient!ab; owns the next node of the ring
    Node* previousNode = nullptr;  // client!ab.l Lclient!ab; raw: breaks the ring's reference cycle (PORTING_PLAN 4.3)

    Node();
    virtual ~Node();

    jboolean isLinked();  // client!ab.a (I)Z
    void unlink();  // client!ab.b (I)V
};

} // namespace rt4

#endif
