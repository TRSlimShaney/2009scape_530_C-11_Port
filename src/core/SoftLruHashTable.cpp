#include "core/SoftLruHashTable.h"

#include "core/HardReferenceNode.h"
#include "core/HashTable.h"
#include "core/ReferenceNode.h"
#include "core/ReferenceNodeFactory.h"
#include "core/SecondaryLinkedList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SoftLruHashTable::SoftLruHashTable(int capacity) {
    queue = jnew<SecondaryLinkedList>();
    this->capacity = capacity;
    int bucketCount;
    for (bucketCount = 1; bucketCount + bucketCount < capacity; bucketCount += bucketCount) {
    }
    available = capacity;
    table = jnew<HashTable>(bucketCount);
}

SoftLruHashTable::~SoftLruHashTable() = default;

void SoftLruHashTable::put(Ref<jvm::JObject> value, int64_t key) {
    remove(key);
    if (available == 0) {
        Ref<ReferenceNode> evicted = jcast<ReferenceNode>(queue->removeHead());
        evicted->unlink();
        evicted->unlinkSecondary();
    } else {
        available--;
    }
    Ref<HardReferenceNode> node = jnew<HardReferenceNode>(value);
    table->put(node, key);
    queue->addTail(node);
    node->secondaryKey = 0LL;
}

void SoftLruHashTable::remove(int64_t key) {
    Ref<ReferenceNode> node = jcast<ReferenceNode>(table->get(key));
    if (node != nullptr) {
        node->unlink();
        node->unlinkSecondary();
        available++;
    }
}

int SoftLruHashTable::size() {
    int count = 0;
    for (Ref<ReferenceNode> node = jcast<ReferenceNode>(queue->head()); node != nullptr; node = jcast<ReferenceNode>(queue->next())) {
        if (!node->isSoft()) {
            count++;
        }
    }
    return count;
}

void SoftLruHashTable::clean(int maxAge) {
    if (ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY == nullptr) {
        return;
    }
    for (Ref<ReferenceNode> node = jcast<ReferenceNode>(queue->head()); node != nullptr; node = jcast<ReferenceNode>(queue->next())) {
        if (node->isSoft()) {
            if (node->get() == nullptr) {
                node->unlink();
                node->unlinkSecondary();
                available++;
            }
        } else if (++node->secondaryKey > (int64_t)maxAge) {
            Ref<ReferenceNode> softNode = ReferenceNodeFactory::SOFT_REFERENCE_NODE_FACTORY->create(node);
            table->put(softNode, node->key);
            SecondaryLinkedList::insertAfter(node, softNode);
            node->unlink();
            node->unlinkSecondary();
        }
    }
}

void SoftLruHashTable::removeSoft() {
    for (Ref<ReferenceNode> node = jcast<ReferenceNode>(queue->head()); node != nullptr; node = jcast<ReferenceNode>(queue->next())) {
        if (node->isSoft()) {
            node->unlink();
            node->unlinkSecondary();
            available++;
        }
    }
}

void SoftLruHashTable::clear() {
    queue->clear();
    table->clear();
    available = capacity;
}

Ref<jvm::JObject> SoftLruHashTable::get(int64_t key) {
    Ref<ReferenceNode> node = jcast<ReferenceNode>(table->get(key));
    if (node == nullptr) {
        return nullptr;
    }
    Ref<jvm::JObject> value = node->get();
    if (value == nullptr) {
        node->unlink();
        node->unlinkSecondary();
        available++;
        return nullptr;
    }
    if (node->isSoft()) {
        Ref<HardReferenceNode> hardNode = jnew<HardReferenceNode>(value);
        table->put(hardNode, node->key);
        queue->addTail(hardNode);
        hardNode->secondaryKey = 0LL;
        node->unlink();
        node->unlinkSecondary();
    } else {
        queue->addTail(node);
        node->secondaryKey = 0LL;
    }
    return value;
}

} // namespace rt4
