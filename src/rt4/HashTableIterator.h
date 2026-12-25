#ifndef RT4_HASHTABLEITERATOR_H
#define RT4_HASHTABLEITERATOR_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class Node;

class HashTableIterator : public jvm::JObject {
public:
    Ref<Node> cursor;
    int bucketIndex = 0;
    Ref<HashTable> table;

    explicit HashTableIterator(Ref<HashTable> table);
    virtual ~HashTableIterator();

    Ref<Node> next();
    Ref<Node> first();
};

} // namespace rt4

#endif
