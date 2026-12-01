// rt4/SecondaryLinkedList.java -> C++11. Hand-ported.
#include "rt4/SecondaryLinkedList.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SecondaryLinkedList ---------------------------------------------------

// client!ce.<init> ()V
SecondaryLinkedList::SecondaryLinkedList() {
    this->sentinel = jnew<SecondaryNode>();
    this->sentinel->secondaryNext = this->sentinel;
    this->sentinel->secondaryPrev = this->sentinel.get();
}

SecondaryLinkedList::~SecondaryLinkedList() {
    // see LinkedList::~LinkedList
    this->clear();
    this->sentinel->secondaryNext = nullptr;
    this->sentinel->secondaryPrev = nullptr;
}

// client!gk.a (Lclient!rg;Lclient!rg;B)V
void SecondaryLinkedList::insertAfter(jvm::Ref<SecondaryNode> after, jvm::Ref<SecondaryNode> node) {
    if (node->secondaryPrev != nullptr) {
        node->unlinkSecondary();
    }
    node->secondaryPrev = after.get();
    node->secondaryNext = after->secondaryNext;
    node->secondaryPrev->secondaryNext = node;
    node->secondaryNext->secondaryPrev = node.get();
}

// client!ce.a (I)I
jint SecondaryLinkedList::size() {
    jint count = 0;
    Ref<SecondaryNode> node = this->sentinel->secondaryNext;
    while (node != this->sentinel) {
        node = node->secondaryNext;
        count++;
    }
    return count;
}

// client!ce.b (B)Lclient!rg;
jvm::Ref<SecondaryNode> SecondaryLinkedList::head() {
    Ref<SecondaryNode> node = this->sentinel->secondaryNext;
    if (this->sentinel == node) {
        this->cursor = nullptr;
        return nullptr;
    } else {
        this->cursor = node->secondaryNext;
        return node;
    }
}

// client!ce.b (I)Lclient!rg;
jvm::Ref<SecondaryNode> SecondaryLinkedList::removeHead() {
    Ref<SecondaryNode> node = this->sentinel->secondaryNext;
    if (node == this->sentinel) {
        return nullptr;
    } else {
        node->unlinkSecondary();
        return node;
    }
}

// client!ce.c (I)Lclient!rg;
jvm::Ref<SecondaryNode> SecondaryLinkedList::next() {
    Ref<SecondaryNode> node = this->cursor;
    if (node == this->sentinel) {
        this->cursor = nullptr;
        return nullptr;
    } else {
        this->cursor = node->secondaryNext;
        return node;
    }
}

// client!ce.a (Lclient!rg;B)V
void SecondaryLinkedList::addTail(jvm::Ref<SecondaryNode> node) {
    if (node->secondaryPrev != nullptr) {
        node->unlinkSecondary();
    }
    node->secondaryPrev = this->sentinel->secondaryPrev;
    node->secondaryNext = this->sentinel;
    node->secondaryPrev->secondaryNext = node;
    node->secondaryNext->secondaryPrev = node.get();
}

// client!ce.d (I)V
void SecondaryLinkedList::clear() {
    while (true) {
        Ref<SecondaryNode> node = this->sentinel->secondaryNext;
        if (this->sentinel == node) {
            this->cursor = nullptr;
            return;
        }
        node->unlinkSecondary();
    }
}


} // namespace rt4
