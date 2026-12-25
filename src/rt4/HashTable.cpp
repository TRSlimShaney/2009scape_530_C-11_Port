#include "rt4/HashTable.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

HashTable::HashTable(int size) {
    nodes = JArray<Ref<Node> >(size);
    bucketCount = size;
    for (int i = 0; i < size; i++) {
        Ref<Node> node = nodes[i] = jnew<Node>();
        node->previousNode = node.get();
        node->nextNode = node;
    }
}

HashTable::~HashTable() {
    // break each bucket's ring (see LinkedList::~LinkedList)
    clear();
    for (int i = 0; i < bucketCount; i++) {
        nodes[i]->nextNode = nullptr;
        nodes[i]->previousNode = nullptr;
    }
}

void HashTable::clear() {
    for (int i = 0; i < bucketCount; i++) {
        Ref<Node> sentinel = nodes[i];
        while (true) {
            Ref<Node> node = sentinel->nextNode;
            if (sentinel == node) {
                break;
            }
            node->unlink();
        }
    }
    iteratorCursor = nullptr;
    getCursor = nullptr;
}

jvm::Ref<Node> HashTable::head() {
    iteratorIndex = 0;
    return next();
}

jvm::Ref<Node> HashTable::next() {
    Ref<Node> node;
    if (iteratorIndex > 0 && iteratorCursor != nodes[iteratorIndex - 1]) {
        node = iteratorCursor;
        iteratorCursor = node->nextNode;
        return node;
    }
    do {
        if (iteratorIndex >= bucketCount) {
            return nullptr;
        }
        node = nodes[iteratorIndex++]->nextNode;
    } while (nodes[iteratorIndex - 1] == node);
    iteratorCursor = node->nextNode;
    return node;
}

void HashTable::put(jvm::Ref<Node> node, int64_t key) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    Ref<Node> bucket = nodes[(int)(key & (int64_t)(bucketCount - 1))];
    node->nextNode = bucket;
    node->key = key;
    node->previousNode = bucket->previousNode;
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = node.get();
}

jvm::Ref<Node> HashTable::get(int64_t key) {
    lastGetKey = key;
    Ref<Node> bucket = nodes[(int)(key & (int64_t)(bucketCount - 1))];
    for (getCursor = bucket->nextNode; getCursor != bucket; getCursor = getCursor->nextNode) {
        if (key == getCursor->key) {
            Ref<Node> found = getCursor;
            getCursor = getCursor->nextNode;
            return found;
        }
    }
    getCursor = nullptr;
    return nullptr;
}

int HashTable::size() {
    int count = 0;
    for (int i = 0; i < bucketCount; i++) {
        Ref<Node> sentinel = nodes[i];
        Ref<Node> node = sentinel->nextNode;
        while (node != sentinel) {
            node = node->nextNode;
            count++;
        }
    }
    return count;
}

int HashTable::toArray(jvm::JArray<jvm::Ref<Node> > dest) {
    int count = 0;
    for (int i = 0; i < bucketCount; i++) {
        Ref<Node> sentinel = nodes[i];
        for (Ref<Node> node = sentinel->nextNode; node != sentinel; node = node->nextNode) {
            dest[count++] = node;
        }
    }
    return count;
}

jvm::Ref<Node> HashTable::nextWithKey() {
    if (getCursor == nullptr) {
        return nullptr;
    }
    Ref<Node> bucket = nodes[(int)(lastGetKey & (int64_t)(bucketCount - 1))];
    while (bucket != getCursor) {
        if (getCursor->key == lastGetKey) {
            Ref<Node> found = getCursor;
            getCursor = getCursor->nextNode;
            return found;
        }
        getCursor = getCursor->nextNode;
    }
    getCursor = nullptr;
    return nullptr;
}

int HashTable::getBucketCount() {
    return bucketCount;
}

} // namespace rt4
