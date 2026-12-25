#ifndef RT4_HASHTABLEITERATOR_H
#define RT4_HASHTABLEITERATOR_H

#include "jvm/jvm.h"
#include "core/HashTable.h"

namespace rt4 {

class NodeTableIterator : public jvm::JObject {
public:
    Ref<Node> cursor;
    int bucketIndex = 0;
    Ref<NodeTable> table;

    explicit NodeTableIterator(Ref<NodeTable> table);
    virtual ~NodeTableIterator();

    Ref<Node> next();
    Ref<Node> first();

protected:
    // Only T goes in, so what comes out is a T.
    template <typename T, typename N> static Ref<T> as(const Ref<N>& node) { return Ref<T>(static_cast<T*>(node.get())); }
};

// Goes over a table without disturbing the table's own position.
template <typename T>
class HashTableIterator : public NodeTableIterator {
    typedef NodeTableIterator Base;

public:
    explicit HashTableIterator(const Ref<HashTable<T>>& table) : Base(table) {}
    Ref<T> first() { return this->template as<T>(Base::first()); }
    Ref<T> next() { return this->template as<T>(Base::next()); }
};

} // namespace rt4

#endif
