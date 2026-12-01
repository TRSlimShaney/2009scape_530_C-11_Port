// rt4/LruHashTable.java -> C++11. Hand-ported.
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

// ---- LruHashTable ----------------------------------------------------------

// client!gn.<init> (I)V
LruHashTable::LruHashTable(jint capacity) {
    this->sentinel = jnew<SecondaryNode>();
    this->queue = jnew<SecondaryLinkedList>();
    jint bucketCount = 1;
    this->available = capacity;
    while (capacity > bucketCount + bucketCount) {
        bucketCount += bucketCount;
    }
    this->capacity = capacity;
    this->table = jnew<HashTable>(bucketCount);
}

LruHashTable::~LruHashTable() {
}

// client!gn.a (JI)Lclient!rg;
jvm::Ref<SecondaryNode> LruHashTable::get(jlong key) {
    Ref<SecondaryNode> node = jvm::jcast<SecondaryNode>(this->table->get(key));
    if (node != nullptr) {
        this->queue->addTail(node);
    }
    return node;
}

// client!gn.a (I)Lclient!ab;
jvm::Ref<Node> LruHashTable::head() {
    return this->table->head();
}

// client!gn.a (Lclient!rg;JB)V
void LruHashTable::put(jvm::Ref<SecondaryNode> node, jlong key) {
    if (this->available == 0) {
        Ref<SecondaryNode> evicted = this->queue->removeHead();
        evicted->unlink();
        evicted->unlinkSecondary();
        if (this->sentinel == evicted) {
            evicted = this->queue->removeHead();
            evicted->unlink();
            evicted->unlinkSecondary();
        }
    } else {
        this->available--;
    }
    this->table->put(node, key);
    this->queue->addTail(node);
}

// client!gn.b (I)Lclient!ab;
jvm::Ref<Node> LruHashTable::next() {
    return this->table->next();
}

// client!gn.c (I)V
void LruHashTable::clear() {
    this->queue->clear();
    this->table->clear();
    this->sentinel = jnew<SecondaryNode>();
    this->available = this->capacity;
}


} // namespace rt4
