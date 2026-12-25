#include "rt4/Node.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Node::Node() {
}

Node::~Node() {
}

bool Node::isLinked() {
    return previousNode != nullptr;
}

void Node::unlink() {
    if (previousNode != nullptr) {
        // previousNode->nextNode is what keeps this node alive: hold it until we are done
        Ref<Node> self;
        Node* previous = previousNode;
        self.swap(previous->nextNode);
        previous->nextNode.swap(nextNode);
        previous->nextNode->previousNode = previous;
        previousNode = nullptr;
    }
}

} // namespace rt4
