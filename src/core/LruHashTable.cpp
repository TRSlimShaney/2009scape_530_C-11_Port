#include "core/LruHashTable.h"

#include <cstdint>

#include "core/HashTable.h"
#include "core/Node.h"
#include "core/Object.h"
#include "core/SecondaryLinkedList.h"
#include "core/SecondaryNode.h"

namespace rt4 {

LruNodeTable::LruNodeTable(int capacity) {
    sentinel = makeRef<SecondaryNode>();
    queue = makeRef<SecondaryNodeList>();
    int bucketCount = 1;
    available = capacity;
    while (capacity > bucketCount + bucketCount) {
        bucketCount += bucketCount;
    }
    this->capacity = capacity;
    table = makeRef<NodeTable>(bucketCount);
}

LruNodeTable::~LruNodeTable() = default;

Ref<SecondaryNode> LruNodeTable::get(int64_t key) {
    Ref<SecondaryNode> node = castRef<SecondaryNode>(table->get(key));
    if (node != nullptr) {
        queue->addTail(node);
    }
    return node;
}

Ref<Node> LruNodeTable::head() {
    return table->head();
}

void LruNodeTable::put(Ref<SecondaryNode> node, int64_t key) {
    if (available == 0) {
        Ref<SecondaryNode> evicted = queue->removeHead();
        evicted->unlink();
        evicted->unlinkSecondary();
        if (sentinel == evicted) {
            evicted = queue->removeHead();
            evicted->unlink();
            evicted->unlinkSecondary();
        }
    } else {
        available--;
    }
    table->put(node, key);
    queue->addTail(node);
}

Ref<Node> LruNodeTable::next() {
    return table->next();
}

void LruNodeTable::clear() {
    queue->clear();
    table->clear();
    sentinel = makeRef<SecondaryNode>();
    available = capacity;
}

} // namespace rt4
