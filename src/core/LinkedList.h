#ifndef RT4_LINKEDLIST_H
#define RT4_LINKEDLIST_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class NodeList : public jvm::JObject {
public:
    Ref<Node> iteratorCursor;
    Ref<Node> sentinel;

    NodeList();
    virtual ~NodeList();

    void clear();
    Ref<Node> tail();
    void addTail(Ref<Node> node);
    void addHead(Ref<Node> node);
    Ref<Node> prev();
    Ref<Node> removeHead();
    Ref<Node> next();
    Ref<Node> head();

protected:
    // Only T goes in, so what comes out is a T.
    template <typename T, typename N> static Ref<T> as(const Ref<N>& node) { return Ref<T>(static_cast<T*>(node.get())); }
};

// A list of T, a kind of Node: a node is in one list at a time.
template <typename T>
class LinkedList : public NodeList {
    typedef NodeList Base;

public:
    Ref<T> head() { return this->template as<T>(Base::head()); }
    Ref<T> next() { return this->template as<T>(Base::next()); }
    Ref<T> tail() { return this->template as<T>(Base::tail()); }
    Ref<T> prev() { return this->template as<T>(Base::prev()); }
    Ref<T> removeHead() { return this->template as<T>(Base::removeHead()); }
    void addTail(const Ref<T>& node) { Base::addTail(node); }
    void addHead(const Ref<T>& node) { Base::addHead(node); }
};

} // namespace rt4

#endif
