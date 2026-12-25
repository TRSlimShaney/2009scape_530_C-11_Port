#include "rt4/HashTableIterator.h"

#include "rt4/HashTable.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

HashTableIterator::HashTableIterator(Ref<HashTable> table) {
    this->table = table;
}

HashTableIterator::~HashTableIterator() {
}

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
