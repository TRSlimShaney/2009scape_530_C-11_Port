#include "core/HashTableIterator.h"

#include "core/HashTable.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

HashTableIterator::HashTableIterator(Ref<HashTable> table) {
    this->table = table;
}

HashTableIterator::~HashTableIterator() = default;

Ref<Node> HashTableIterator::next() {
    Ref<Node> node;
    if (bucketIndex > 0 && table->nodes[bucketIndex - 1] != cursor) {
        node = cursor;
        cursor = node->nextNode;
        return node;
    }
    do {
        if (table->bucketCount <= bucketIndex) {
            return nullptr;
        }
        node = table->nodes[bucketIndex++]->nextNode;
    } while (node == table->nodes[bucketIndex - 1]);
    cursor = node->nextNode;
    return node;
}

Ref<Node> HashTableIterator::first() {
    bucketIndex = 0;
    return next();
}

} // namespace rt4
