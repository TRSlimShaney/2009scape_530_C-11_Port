#include "core/SecondaryLinkedList.h"

#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SecondaryNodeList::SecondaryNodeList() {
    sentinel = makeRef<SecondaryNode>();
    sentinel->secondaryNext = sentinel;
    sentinel->secondaryPrev = sentinel.get();
}

SecondaryNodeList::~SecondaryNodeList() {
    // see NodeList::~NodeList
    clear();
    sentinel->secondaryNext = nullptr;
    sentinel->secondaryPrev = nullptr;
}

void SecondaryNodeList::insertAfter(Ref<SecondaryNode> after, Ref<SecondaryNode> node) {
    if (node->secondaryPrev != nullptr) {
        node->unlinkSecondary();
    }
    node->secondaryPrev = after.get();
    node->secondaryNext = after->secondaryNext;
    node->secondaryPrev->secondaryNext = node;
    node->secondaryNext->secondaryPrev = node.get();
}

int SecondaryNodeList::size() {
    int count = 0;
    Ref<SecondaryNode> node = sentinel->secondaryNext;
    while (node != sentinel) {
        node = node->secondaryNext;
        count++;
    }
    return count;
}

Ref<SecondaryNode> SecondaryNodeList::head() {
    Ref<SecondaryNode> node = sentinel->secondaryNext;
    if (sentinel == node) {
        cursor = nullptr;
        return nullptr;
    } else {
        cursor = node->secondaryNext;
        return node;
    }
}

Ref<SecondaryNode> SecondaryNodeList::removeHead() {
    Ref<SecondaryNode> node = sentinel->secondaryNext;
    if (node == sentinel) {
        return nullptr;
    } else {
        node->unlinkSecondary();
        return node;
    }
}

Ref<SecondaryNode> SecondaryNodeList::next() {
    Ref<SecondaryNode> node = cursor;
    if (node == sentinel) {
        cursor = nullptr;
        return nullptr;
    } else {
        cursor = node->secondaryNext;
        return node;
    }
}

void SecondaryNodeList::addTail(Ref<SecondaryNode> node) {
    if (node->secondaryPrev != nullptr) {
        node->unlinkSecondary();
    }
    node->secondaryPrev = sentinel->secondaryPrev;
    node->secondaryNext = sentinel;
    node->secondaryPrev->secondaryNext = node;
    node->secondaryNext->secondaryPrev = node.get();
}

void SecondaryNodeList::clear() {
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
