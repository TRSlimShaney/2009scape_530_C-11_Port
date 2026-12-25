#include "core/HashTableIterator.h"

#include "core/HashTable.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

NodeTableIterator::NodeTableIterator(Ref<NodeTable> table) {
    this->table = table;
}

NodeTableIterator::~NodeTableIterator() = default;

Ref<Node> NodeTableIterator::next() {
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

Ref<Node> NodeTableIterator::first() {
    bucketIndex = 0;
    return next();
}

} // namespace rt4
