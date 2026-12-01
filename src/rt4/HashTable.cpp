// rt4/HashTable.java -> C++11. Hand-ported.
#include "rt4/HashTable.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- HashTable -------------------------------------------------------------

// client!sc.<init> (I)V
HashTable::HashTable(jint size) {
    this->nodes = JArray<Ref<Node> >(size);
    this->bucketCount = size;
    for (jint i = 0; i < size; i++) {
        Ref<Node> node = this->nodes[i] = jnew<Node>();
        node->previousNode = node.get();
        node->nextNode = node;
    }
}

HashTable::~HashTable() {
    // break each bucket's ring (see LinkedList::~LinkedList)
    this->clear();
    for (jint i = 0; i < this->bucketCount; i++) {
        this->nodes[i]->nextNode = nullptr;
        this->nodes[i]->previousNode = nullptr;
    }
}

// client!sc.a (I)V
void HashTable::clear() {
    for (jint i = 0; i < this->bucketCount; i++) {
        Ref<Node> sentinel = this->nodes[i];
        while (true) {
            Ref<Node> node = sentinel->nextNode;
            if (sentinel == node) {
                break;
            }
            node->unlink();
        }
    }
    this->iteratorCursor = nullptr;
    this->getCursor = nullptr;
}

// client!sc.c (I)Lclient!ab;
jvm::Ref<Node> HashTable::head() {
    this->iteratorIndex = 0;
    return this->next();
}

// client!sc.d (I)Lclient!ab;
jvm::Ref<Node> HashTable::next() {
    Ref<Node> node;
    if (this->iteratorIndex > 0 && this->iteratorCursor != this->nodes[this->iteratorIndex - 1]) {
        node = this->iteratorCursor;
        this->iteratorCursor = node->nextNode;
        return node;
    }
    do {
        if (this->iteratorIndex >= this->bucketCount) {
            return nullptr;
        }
        node = this->nodes[this->iteratorIndex++]->nextNode;
    } while (this->nodes[this->iteratorIndex - 1] == node);
    this->iteratorCursor = node->nextNode;
    return node;
}

// client!sc.a (ILclient!ab;J)V
void HashTable::put(jvm::Ref<Node> node, jlong key) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    Ref<Node> bucket = this->nodes[(jint)(key & (jlong)(this->bucketCount - 1))];
    node->nextNode = bucket;
    node->key = key;
    node->previousNode = bucket->previousNode;
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = node.get();
}

// client!sc.a (JI)Lclient!ab;
jvm::Ref<Node> HashTable::get(jlong key) {
    this->lastGetKey = key;
    Ref<Node> bucket = this->nodes[(jint)(key & (jlong)(this->bucketCount - 1))];
    for (this->getCursor = bucket->nextNode; this->getCursor != bucket; this->getCursor = this->getCursor->nextNode) {
        if (key == this->getCursor->key) {
            Ref<Node> found = this->getCursor;
            this->getCursor = this->getCursor->nextNode;
            return found;
        }
    }
    this->getCursor = nullptr;
    return nullptr;
}

// client!sc.e (I)I
jint HashTable::size() {
    jint count = 0;
    for (jint i = 0; i < this->bucketCount; i++) {
        Ref<Node> sentinel = this->nodes[i];
        Ref<Node> node = sentinel->nextNode;
        while (node != sentinel) {
            node = node->nextNode;
            count++;
        }
    }
    return count;
}

// client!sc.a ([Lclient!ab;I)I
jint HashTable::toArray(jvm::JArray<jvm::Ref<Node> > dest) {
    jint count = 0;
    for (jint i = 0; i < this->bucketCount; i++) {
        Ref<Node> sentinel = this->nodes[i];
        for (Ref<Node> node = sentinel->nextNode; node != sentinel; node = node->nextNode) {
            dest[count++] = node;
        }
    }
    return count;
}

// client!sc.f (I)Lclient!ab;
jvm::Ref<Node> HashTable::nextWithKey() {
    if (this->getCursor == nullptr) {
        return nullptr;
    }
    Ref<Node> bucket = this->nodes[(jint)(this->lastGetKey & (jlong)(this->bucketCount - 1))];
    while (bucket != this->getCursor) {
        if (this->getCursor->key == this->lastGetKey) {
            Ref<Node> found = this->getCursor;
            this->getCursor = this->getCursor->nextNode;
            return found;
        }
        this->getCursor = this->getCursor->nextNode;
    }
    this->getCursor = nullptr;
    return nullptr;
}

// client!sc.g (I)I
jint HashTable::getBucketCount() {
    return this->bucketCount;
}


} // namespace rt4
