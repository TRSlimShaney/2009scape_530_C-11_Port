// rt4/SoftLruHashTable.java -> C++11. Hand-ported.
#include "rt4/SoftLruHashTable.h"

#include "rt4/HardReferenceNode.h"
#include "rt4/HashTable.h"
#include "rt4/ReferenceNode.h"
#include "rt4/ReferenceNodeFactory.h"
#include "rt4/SecondaryLinkedList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftLruHashTable ------------------------------------------------------

// client!n.<init> (I)V
SoftLruHashTable::SoftLruHashTable(jint capacity) {
    this->queue = jnew<SecondaryLinkedList>();
    this->capacity = capacity;
    jint bucketCount;
    for (bucketCount = 1; bucketCount + bucketCount < capacity; bucketCount += bucketCount) {
    }
    this->available = capacity;
    this->table = jnew<HashTable>(bucketCount);
}

SoftLruHashTable::~SoftLruHashTable() {
}

// client!n.a (BLjava/lang/Object;J)V
void SoftLruHashTable::put(jvm::Ref<jvm::JObject> value, jlong key) {
    this->remove(key);
    if (this->available == 0) {
        Ref<ReferenceNode> evicted = jvm::jcast<ReferenceNode>(this->queue->removeHead());
        evicted->unlink();
        evicted->unlinkSecondary();
    } else {
        this->available--;
    }
    Ref<HardReferenceNode> node = jnew<HardReferenceNode>(value);
    this->table->put(node, key);
    this->queue->addTail(node);
    node->secondaryKey = 0LL;
}

// client!n.a (JB)V
void SoftLruHashTable::remove(jlong key) {
    Ref<ReferenceNode> node = jvm::jcast<ReferenceNode>(this->table->get(key));
    if (node != nullptr) {
        node->unlink();
        node->unlinkSecondary();
        this->available++;
    }
}

// client!n.a (I)I
jint SoftLruHashTable::size() {
    jint count = 0;
    for (Ref<ReferenceNode> node = jvm::jcast<ReferenceNode>(this->queue->head()); node != nullptr; node = jvm::jcast<ReferenceNode>(this->queue->next())) {
        if (!node->isSoft()) {
            count++;
        }
    }
    return count;
}

// client!n.c (II)V
void SoftLruHashTable::clean(jint maxAge) {
    if (ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY == nullptr) {
        return;
    }
    for (Ref<ReferenceNode> node = jvm::jcast<ReferenceNode>(this->queue->head()); node != nullptr; node = jvm::jcast<ReferenceNode>(this->queue->next())) {
        if (node->isSoft()) {
            if (node->get() == nullptr) {
                node->unlink();
                node->unlinkSecondary();
                this->available++;
            }
        } else if (++node->secondaryKey > (jlong)maxAge) {
            Ref<ReferenceNode> softNode = ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY->create(node);
            this->table->put(softNode, node->key);
            SecondaryLinkedList::insertAfter(node, softNode);
            node->unlink();
            node->unlinkSecondary();
        }
    }
}

// client!n.b (B)V
void SoftLruHashTable::removeSoft() {
    for (Ref<ReferenceNode> node = jvm::jcast<ReferenceNode>(this->queue->head()); node != nullptr; node = jvm::jcast<ReferenceNode>(this->queue->next())) {
        if (node->isSoft()) {
            node->unlink();
            node->unlinkSecondary();
            this->available++;
        }
    }
}

// client!n.c (I)V
void SoftLruHashTable::clear() {
    this->queue->clear();
    this->table->clear();
    this->available = this->capacity;
}

// client!n.b (JB)Ljava/lang/Object;
jvm::Ref<jvm::JObject> SoftLruHashTable::get(jlong key) {
    Ref<ReferenceNode> node = jvm::jcast<ReferenceNode>(this->table->get(key));
    if (node == nullptr) {
        return nullptr;
    }
    Ref<jvm::JObject> value = node->get();
    if (value == nullptr) {
        node->unlink();
        node->unlinkSecondary();
        this->available++;
        return nullptr;
    }
    if (node->isSoft()) {
        Ref<HardReferenceNode> hardNode = jnew<HardReferenceNode>(value);
        this->table->put(hardNode, node->key);
        this->queue->addTail(hardNode);
        hardNode->secondaryKey = 0LL;
        node->unlink();
        node->unlinkSecondary();
    } else {
        this->queue->addTail(node);
        node->secondaryKey = 0LL;
    }
    return value;
}


} // namespace rt4
