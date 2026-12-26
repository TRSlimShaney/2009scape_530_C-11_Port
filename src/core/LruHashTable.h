#ifndef RT4_LRUHASHTABLE_H
#define RT4_LRUHASHTABLE_H

#include <cstdint>

#include "core/HashTable.h"
#include "core/Object.h"
#include "core/SecondaryLinkedList.h"

namespace rt4 {

class LruNodeTable : public Object {
public:
    Ref<SecondaryNode> sentinel;
    Ref<SecondaryNodeList> queue;
    int available{};
    int capacity{};
    Ref<NodeTable> table;

    explicit LruNodeTable(int capacity);
    virtual ~LruNodeTable();

    Ref<SecondaryNode> get(int64_t key);
    Ref<Node> head();
    void put(Ref<SecondaryNode> node, int64_t key);
    Ref<Node> next();
    void clear();

protected:
    // Only T goes in, so what comes out is a T.
    template <typename T, typename N> static Ref<T> as(const Ref<N>& node) { return Ref<T>(static_cast<T*>(node.get())); }
};

// A table that drops the T used longest ago when it is full.
template <typename T>
class LruHashTable : public LruNodeTable {
    typedef LruNodeTable Base;

public:
    explicit LruHashTable(int capacity) : Base(capacity) {}
    Ref<T> head() { return this->template as<T>(Base::head()); }
    Ref<T> next() { return this->template as<T>(Base::next()); }
    Ref<T> get(int64_t key) { return this->template as<T>(Base::get(key)); }
    void put(const Ref<T>& node, int64_t key) { Base::put(node, key); }
};

} // namespace rt4

#endif
