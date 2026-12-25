#ifndef RT4_LINKEDLIST_H
#define RT4_LINKEDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;

class LinkedList : public jvm::JObject {
public:
    Ref<Node> iteratorCursor;
    Ref<Node> sentinel;

    LinkedList();
    virtual ~LinkedList();

    void clear();
    Ref<Node> tail();
    void addTail(Ref<Node> node);
    void addHead(Ref<Node> node);
    Ref<Node> prev();
    Ref<Node> removeHead();
    Ref<Node> next();
    Ref<Node> head();
};

} // namespace rt4

#endif
