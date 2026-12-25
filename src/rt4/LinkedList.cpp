#include "rt4/LinkedList.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

LinkedList::LinkedList() {
    sentinel = jnew<Node>();
    sentinel->previousNode = sentinel.get();
    sentinel->nextNode = sentinel;
}

LinkedList::~LinkedList() {
    // Java lets the GC collect the ring; here the ring owns itself, so take it apart.
    // Nodes still in the list end up unlinked (Java would leave them linked to a dead list).
    clear();
    sentinel->nextNode = nullptr;
    sentinel->previousNode = nullptr;
}

void LinkedList::clear() {
    while (true) {
        Ref<Node> node = sentinel->nextNode;
        if (node == sentinel) {
            iteratorCursor = nullptr;
            return;
        }
        node->unlink();
    }
}

jvm::Ref<Node> LinkedList::tail() {
    Ref<Node> node(sentinel->previousNode);
    if (sentinel == node) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->previousNode;
        return node;
    }
}

void LinkedList::addTail(jvm::Ref<Node> node) {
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

void LinkedList::addHead(jvm::Ref<Node> node) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    node->nextNode = sentinel->nextNode;
    node->previousNode = sentinel.get();
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = node.get();
}

jvm::Ref<Node> LinkedList::prev() {
    Ref<Node> node = iteratorCursor;
    if (sentinel == node) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->previousNode;
        return node;
    }
}

jvm::Ref<Node> LinkedList::removeHead() {
    Ref<Node> node = sentinel->nextNode;
    if (sentinel == node) {
        return nullptr;
    } else {
        node->unlink();
        return node;
    }
}

jvm::Ref<Node> LinkedList::next() {
    Ref<Node> node = iteratorCursor;
    if (node == sentinel) {
        iteratorCursor = nullptr;
        return nullptr;
    } else {
        iteratorCursor = node->nextNode;
        return node;
    }
}

jvm::Ref<Node> LinkedList::head() {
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
