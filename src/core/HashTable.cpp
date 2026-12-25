#include "core/HashTable.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

NodeTable::NodeTable(int size) {
    nodes = JArray<Ref<Node>>(size);
    bucketCount = size;
    for (int i = 0; i < size; i++) {
        Ref<Node> node = nodes[i] = jnew<Node>();
        node->previousNode = node.get();
        node->nextNode = node;
    }
}

NodeTable::~NodeTable() {
    // break each bucket's ring (see NodeList::~NodeList)
    clear();
    for (int i = 0; i < bucketCount; i++) {
        nodes[i]->nextNode = nullptr;
        nodes[i]->previousNode = nullptr;
    }
}

void NodeTable::clear() {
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

Ref<Node> NodeTable::head() {
    iteratorIndex = 0;
    return next();
}

Ref<Node> NodeTable::next() {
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

void NodeTable::put(Ref<Node> node, int64_t key) {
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

Ref<Node> NodeTable::get(int64_t key) {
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

int NodeTable::size() {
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

int NodeTable::toArray(JArray<Ref<Node>> dest) {
    int count = 0;
    for (int i = 0; i < bucketCount; i++) {
        Ref<Node> sentinel = nodes[i];
        for (Ref<Node> node = sentinel->nextNode; node != sentinel; node = node->nextNode) {
            dest[count++] = node;
        }
    }
    return count;
}

Ref<Node> NodeTable::nextWithKey() {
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

int NodeTable::getBucketCount() {
    return bucketCount;
}

} // namespace rt4
