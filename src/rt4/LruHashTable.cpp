#include "rt4/LruHashTable.h"

#include "rt4/HashTable.h"
#include "rt4/Node.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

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

LruHashTable::~LruHashTable() {
}

jvm::Ref<SecondaryNode> LruHashTable::get(int64_t key) {
    Ref<SecondaryNode> node = jvm::jcast<SecondaryNode>(table->get(key));
    if (node != nullptr) {
        queue->addTail(node);
    }
    return node;
}

jvm::Ref<Node> LruHashTable::head() {
    return table->head();
}

void LruHashTable::put(jvm::Ref<SecondaryNode> node, int64_t key) {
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

jvm::Ref<Node> LruHashTable::next() {
    return table->next();
}

void LruHashTable::clear() {
    queue->clear();
    table->clear();
    sentinel = jnew<SecondaryNode>();
    available = capacity;
}

} // namespace rt4
