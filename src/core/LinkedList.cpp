#include "core/LinkedList.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

NodeList::NodeList() {
    sentinel = makeRef<Node>();
    sentinel->previousNode = sentinel.get();
    sentinel->nextNode = sentinel;
}

NodeList::~NodeList() {
    // Java lets the GC collect the ring; here the ring owns itself, so take it apart.
    // Nodes still in the list end up unlinked (Java would leave them linked to a dead list).
    clear();
    sentinel->nextNode = nullptr;
    sentinel->previousNode = nullptr;
}

void NodeList::clear() {
    while (true) {
        Ref<Node> node = sentinel->nextNode;
        if (node == sentinel) {
            iteratorCursor = nullptr;
            return;
        }
        node->unlink();
    }
}

Ref<Node> NodeList::tail() {
    Ref<Node> node(sentinel->previousNode);
    if (sentinel == node) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->previousNode;
        return node;
    }
}

void NodeList::addTail(Ref<Node> node) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    // as Java's four assignments, but handing the references over instead of counting copies
    Node* added = node.get();
    Node* last = sentinel->previousNode;
    node.swap(last->nextNode);  // node is now the sentinel
    added->nextNode.swap(node);
    added->previousNode = last;
    sentinel->previousNode = added;
}

void NodeList::addHead(Ref<Node> node) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    node->nextNode = sentinel->nextNode;
    node->previousNode = sentinel.get();
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = node.get();
}

Ref<Node> NodeList::prev() {
    Ref<Node> node = iteratorCursor;
    if (sentinel == node) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->previousNode;
        return node;
    }
}

Ref<Node> NodeList::removeHead() {
    Ref<Node> node = sentinel->nextNode;
    if (sentinel == node) {
        return nullptr;
    } else {
        node->unlink();
        return node;
    }
}

Ref<Node> NodeList::next() {
    Ref<Node> node = iteratorCursor;
    if (node == sentinel) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->nextNode;
        return node;
    }
}

Ref<Node> NodeList::head() {
    Ref<Node> node = sentinel->nextNode;
    if (sentinel == node) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->nextNode;
        return node;
    }
}

} // namespace rt4
