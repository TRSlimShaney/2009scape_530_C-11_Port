#ifndef RT4_LRUHASHTABLE_H
#define RT4_LRUHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class Node;
class SecondaryLinkedList;
class SecondaryNode;

class LruHashTable : public jvm::JObject {
public:
    Ref<SecondaryNode> sentinel;
    Ref<SecondaryLinkedList> queue;
    int available{};
    int capacity{};
    Ref<HashTable> table;

    explicit LruHashTable(int capacity);
    virtual ~LruHashTable();

    Ref<SecondaryNode> get(int64_t key);
    Ref<Node> head();
    void put(Ref<SecondaryNode> node, int64_t key);
    Ref<Node> next();
    void clear();
};

} // namespace rt4

#endif
