#ifndef RT4_HASHTABLE_H
#define RT4_HASHTABLE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class NodeTable : public jvm::JObject {
public:
    Ref<Node> getCursor;
    int64_t lastGetKey{};
    Ref<Node> iteratorCursor;
    int iteratorIndex = 0;
    JArray<Ref<Node>> nodes;
    int bucketCount{};

    explicit NodeTable(int size);
    virtual ~NodeTable();

    void clear();
    Ref<Node> head();
    Ref<Node> next();
    void put(Ref<Node> node, int64_t key);
    Ref<Node> get(int64_t key);
    int size();
    int toArray(JArray<Ref<Node>> dest);
    Ref<Node> nextWithKey();
    int getBucketCount();

protected:
    // Only T goes in, so what comes out is a T.
    template <typename T, typename N> static Ref<T> as(const Ref<N>& node) { return Ref<T>(static_cast<T*>(node.get())); }
};

// A table of T, a kind of Node, by number. Its order, bucket by bucket, is part of how the game behaves.
template <typename T>
class HashTable : public NodeTable {
    typedef NodeTable Base;

public:
    explicit HashTable(int size) : Base(size) {}
    Ref<T> head() { return this->template as<T>(Base::head()); }
    Ref<T> next() { return this->template as<T>(Base::next()); }
    Ref<T> nextWithKey() { return this->template as<T>(Base::nextWithKey()); }
    Ref<T> get(int64_t key) { return this->template as<T>(Base::get(key)); }
    void put(const Ref<T>& node, int64_t key) { Base::put(node, key); }
};

} // namespace rt4

#endif
