// rt4/HashTableIterator.java -> C++11. Hand-ported.
#include "rt4/HashTableIterator.h"

#include "rt4/HashTable.h"
#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- HashTableIterator -----------------------------------------------------

// client!l.<init> (Lclient!sc;)V
HashTableIterator::HashTableIterator(jvm::Ref<HashTable> table) {
    this->table = table;
}

HashTableIterator::~HashTableIterator() {
}

// client!l.a (I)Lclient!ab;
jvm::Ref<Node> HashTableIterator::next() {
    Ref<Node> node;
    if (this->bucketIndex > 0 && this->table->nodes[this->bucketIndex - 1] != this->cursor) {
        node = this->cursor;
        this->cursor = node->nextNode;
        return node;
    }
    do {
        if (this->table->bucketCount <= this->bucketIndex) {
            return nullptr;
        }
        node = this->table->nodes[this->bucketIndex++]->nextNode;
    } while (node == this->table->nodes[this->bucketIndex - 1]);
    this->cursor = node->nextNode;
    return node;
}

// client!l.a (B)Lclient!ab;
jvm::Ref<Node> HashTableIterator::first() {
    this->bucketIndex = 0;
    return this->next();
}


} // namespace rt4
