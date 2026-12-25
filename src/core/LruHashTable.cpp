#include "core/LruHashTable.h"

#include "core/HashTable.h"
#include "core/Node.h"
#include "core/SecondaryLinkedList.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

LruHashTable::LruHashTable(int capacity) {
    sentinel = jnew<SecondaryNode>();
    queue = jnew<SecondaryLinkedList>();
    int bucketCount = 1;
    available = capacity;
    while (capacity > bucketCount + bucketCount) {
        bucketCount += bucketCount;
    }
    this->capacity = capacity;
    table = jnew<HashTable>(bucketCount);
}

LruHashTable::~LruHashTable() = default;

Ref<SecondaryNode> LruHashTable::get(int64_t key) {
    Ref<SecondaryNode> node = jcast<SecondaryNode>(table->get(key));
    if (node != nullptr) {
        queue->addTail(node);
    }
    return node;
}

Ref<Node> LruHashTable::head() {
    return table->head();
}

void LruHashTable::put(Ref<SecondaryNode> node, int64_t key) {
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

Ref<Node> LruHashTable::next() {
    return table->next();
}

void LruHashTable::clear() {
    queue->clear();
    table->clear();
    sentinel = jnew<SecondaryNode>();
    available = capacity;
}

} // namespace rt4
