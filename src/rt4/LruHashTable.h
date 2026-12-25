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
    jvm::Ref<SecondaryNode> sentinel;
    jvm::Ref<SecondaryLinkedList> queue;
    int available{};
    int capacity{};
    jvm::Ref<HashTable> table;

    explicit LruHashTable(int capacity);
    virtual ~LruHashTable();

    jvm::Ref<SecondaryNode> get(int64_t key);
    jvm::Ref<Node> head();
    void put(jvm::Ref<SecondaryNode> node, int64_t key);
    jvm::Ref<Node> next();
    void clear();
};

} // namespace rt4

#endif
