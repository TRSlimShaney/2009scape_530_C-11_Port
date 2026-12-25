#ifndef RT4_HASHTABLE_H
#define RT4_HASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;

class HashTable : public jvm::JObject {
public:
    Ref<Node> getCursor;
    int64_t lastGetKey{};
    Ref<Node> iteratorCursor;
    int iteratorIndex = 0;
    JArray<Ref<Node>> nodes;
    int bucketCount{};

    explicit HashTable(int size);
    virtual ~HashTable();

    void clear();
    Ref<Node> head();
    Ref<Node> next();
    void put(Ref<Node> node, int64_t key);
    Ref<Node> get(int64_t key);
    int size();
    int toArray(JArray<Ref<Node>> dest);
    Ref<Node> nextWithKey();
    int getBucketCount();
};

} // namespace rt4

#endif
