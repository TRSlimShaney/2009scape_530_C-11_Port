#ifndef RT4_HASHTABLEITERATOR_H
#define RT4_HASHTABLEITERATOR_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class Node;

class HashTableIterator : public jvm::JObject {
public:
    jvm::Ref<Node> cursor;
    int bucketIndex = 0;
    jvm::Ref<HashTable> table;

    explicit HashTableIterator(jvm::Ref<HashTable> table);
    virtual ~HashTableIterator();

    jvm::Ref<Node> next();
    jvm::Ref<Node> first();
};

} // namespace rt4

#endif
