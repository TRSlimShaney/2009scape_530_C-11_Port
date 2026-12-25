#ifndef RT4_SECONDARYLINKEDLIST_H
#define RT4_SECONDARYLINKEDLIST_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class SecondaryNodeList : public jvm::JObject {
public:
    Ref<SecondaryNode> cursor;
    Ref<SecondaryNode> sentinel;

    SecondaryNodeList();
    virtual ~SecondaryNodeList();

    static void insertAfter(Ref<SecondaryNode> after, Ref<SecondaryNode> node);
    int size();
    Ref<SecondaryNode> head();
    Ref<SecondaryNode> removeHead();
    Ref<SecondaryNode> next();
    void addTail(Ref<SecondaryNode> node);
    void clear();

protected:
    // Only T goes in, so what comes out is a T.
    template <typename T, typename N> static Ref<T> as(const Ref<N>& node) { return Ref<T>(static_cast<T*>(node.get())); }
};

// A list through a node's second pair of links, so that it can be in a table too.
template <typename T>
class SecondaryLinkedList : public SecondaryNodeList {
    typedef SecondaryNodeList Base;

public:
    Ref<T> head() { return this->template as<T>(Base::head()); }
    Ref<T> next() { return this->template as<T>(Base::next()); }
    Ref<T> removeHead() { return this->template as<T>(Base::removeHead()); }
    void addTail(const Ref<T>& node) { Base::addTail(node); }
};

} // namespace rt4

#endif
