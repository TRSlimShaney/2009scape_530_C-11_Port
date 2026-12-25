// rt4/Node.java -> C++11. Hand-ported.
#include "rt4/Node.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Node ------------------------------------------------------------------

Node::Node() {
}

Node::~Node() {
}

// client!ab.a (I)Z
jboolean Node::isLinked() {
    return this->previousNode != nullptr;
}

// client!ab.b (I)V
void Node::unlink() {
    if (this->previousNode != nullptr) {
        // previousNode->nextNode is what keeps this node alive: hold it until we are done
        Ref<Node> self;
        Node* previous = this->previousNode;
        self.swap(previous->nextNode);
        previous->nextNode.swap(this->nextNode);
        previous->nextNode->previousNode = previous;
        this->previousNode = nullptr;
    }
}


} // namespace rt4
