// rt4/LinkedList.java -> C++11. Hand-ported.
#include "rt4/LinkedList.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LinkedList ------------------------------------------------------------

// client!ih.<init> ()V
LinkedList::LinkedList() {
    this->sentinel = jnew<Node>();
    this->sentinel->previousNode = this->sentinel.get();
    this->sentinel->nextNode = this->sentinel;
}

LinkedList::~LinkedList() {
    // Java lets the GC collect the ring; here the ring owns itself, so take it apart.
    // Nodes still in the list end up unlinked (Java would leave them linked to a dead list).
    this->clear();
    this->sentinel->nextNode = nullptr;
    this->sentinel->previousNode = nullptr;
}

// client!ih.a (I)V
void LinkedList::clear() {
    while (true) {
        Ref<Node> node = this->sentinel->nextNode;
        if (node == this->sentinel) {
            this->iteratorCursor = nullptr;
            return;
        }
        node->unlink();
    }
}

// client!ih.b (I)Lclient!ab;
jvm::Ref<Node> LinkedList::tail() {
    Ref<Node> node(this->sentinel->previousNode);
    if (this->sentinel == node) {
        this->iteratorCursor = nullptr;
        return nullptr;
    } else {
        this->iteratorCursor = node->previousNode;
        return node;
    }
}

// client!ih.a (ZLclient!ab;)V
void LinkedList::addTail(jvm::Ref<Node> node) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    // as Java's four assignments, but handing the references over instead of counting copies
    Node* added = node.get();
    Node* last = this->sentinel->previousNode;
    node.swap(last->nextNode);  // node is now the sentinel
    added->nextNode.swap(node);
    added->previousNode = last;
    this->sentinel->previousNode = added;
}

// client!ih.a (ILclient!ab;)V
void LinkedList::addHead(jvm::Ref<Node> node) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    node->nextNode = this->sentinel->nextNode;
    node->previousNode = this->sentinel.get();
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = node.get();
}

// client!ih.d (I)Lclient!ab;
jvm::Ref<Node> LinkedList::prev() {
    Ref<Node> node = this->iteratorCursor;
    if (this->sentinel == node) {
        this->iteratorCursor = nullptr;
        return nullptr;
    } else {
        this->iteratorCursor = node->previousNode;
        return node;
    }
}

// client!ih.a (B)Lclient!ab;
jvm::Ref<Node> LinkedList::removeHead() {
    Ref<Node> node = this->sentinel->nextNode;
    if (this->sentinel == node) {
        return nullptr;
    } else {
        node->unlink();
        return node;
    }
}

// client!ih.e (I)Lclient!ab;
jvm::Ref<Node> LinkedList::next() {
    Ref<Node> node = this->iteratorCursor;
    if (node == this->sentinel) {
        this->iteratorCursor = nullptr;
        return nullptr;
    } else {
        this->iteratorCursor = node->nextNode;
        return node;
    }
}

// client!ih.f (I)Lclient!ab;
jvm::Ref<Node> LinkedList::head() {
    Ref<Node> node = this->sentinel->nextNode;
    if (this->sentinel == node) {
        this->iteratorCursor = nullptr;
        return nullptr;
    } else {
        this->iteratorCursor = node->nextNode;
        return node;
    }
}


} // namespace rt4
