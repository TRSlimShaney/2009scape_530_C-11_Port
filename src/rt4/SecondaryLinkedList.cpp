#include "rt4/SecondaryLinkedList.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SecondaryLinkedList::SecondaryLinkedList() {
    sentinel = jnew<SecondaryNode>();
    sentinel->secondaryNext = sentinel;
    sentinel->secondaryPrev = sentinel.get();
}

SecondaryLinkedList::~SecondaryLinkedList() {
    // see LinkedList::~LinkedList
    clear();
    sentinel->secondaryNext = nullptr;
    sentinel->secondaryPrev = nullptr;
}

void SecondaryLinkedList::insertAfter(jvm::Ref<SecondaryNode> after, jvm::Ref<SecondaryNode> node) {
    if (node->secondaryPrev != nullptr) {
        node->unlinkSecondary();
    }
    node->secondaryPrev = after.get();
    node->secondaryNext = after->secondaryNext;
    node->secondaryPrev->secondaryNext = node;
    node->secondaryNext->secondaryPrev = node.get();
}

int SecondaryLinkedList::size() {
    int count = 0;
    Ref<SecondaryNode> node = sentinel->secondaryNext;
    while (node != sentinel) {
        node = node->secondaryNext;
        count++;
    }
    return count;
}

jvm::Ref<SecondaryNode> SecondaryLinkedList::head() {
    Ref<SecondaryNode> node = sentinel->secondaryNext;
    if (sentinel == node) {
        cursor = nullptr;
        return nullptr;
    } else {
        cursor = node->secondaryNext;
        return node;
    }
}

jvm::Ref<SecondaryNode> SecondaryLinkedList::removeHead() {
    Ref<SecondaryNode> node = sentinel->secondaryNext;
    if (node == sentinel) {
        return nullptr;
    } else {
        node->unlinkSecondary();
        return node;
    }
}

jvm::Ref<SecondaryNode> SecondaryLinkedList::next() {
    Ref<SecondaryNode> node = cursor;
    if (node == sentinel) {
        cursor = nullptr;
        return nullptr;
    } else {
        cursor = node->secondaryNext;
        return node;
    }
}

void SecondaryLinkedList::addTail(jvm::Ref<SecondaryNode> node) {
    if (node->secondaryPrev != nullptr) {
        node->unlinkSecondary();
    }
    node->secondaryPrev = sentinel->secondaryPrev;
    node->secondaryNext = sentinel;
    node->secondaryPrev->secondaryNext = node;
    node->secondaryNext->secondaryPrev = node.get();
}

void SecondaryLinkedList::clear() {
    while (true) {
        Ref<SecondaryNode> node = sentinel->secondaryNext;
        if (sentinel == node) {
            cursor = nullptr;
            return;
        }
        node->unlinkSecondary();
    }
}

} // namespace rt4
