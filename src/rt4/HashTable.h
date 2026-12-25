#ifndef RT4_HASHTABLE_H
#define RT4_HASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;

class HashTable : public jvm::JObject {
public:
    jvm::Ref<Node> getCursor;
    int64_t lastGetKey{};
    jvm::Ref<Node> iteratorCursor;
    int iteratorIndex = 0;
    jvm::JArray<jvm::Ref<Node> > nodes;
    int bucketCount{};

    explicit HashTable(int size);
    virtual ~HashTable();

    void clear();
    jvm::Ref<Node> head();
    jvm::Ref<Node> next();
    void put(jvm::Ref<Node> node, int64_t key);
    jvm::Ref<Node> get(int64_t key);
    int size();
    int toArray(jvm::JArray<jvm::Ref<Node> > dest);
    jvm::Ref<Node> nextWithKey();
    int getBucketCount();
};

} // namespace rt4

#endif
