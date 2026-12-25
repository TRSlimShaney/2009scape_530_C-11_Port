#ifndef RT4_LINKEDLIST_H
#define RT4_LINKEDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;

class LinkedList : public jvm::JObject {
public:
    jvm::Ref<Node> iteratorCursor;
    jvm::Ref<Node> sentinel;

    LinkedList();
    virtual ~LinkedList();

    void clear();
    jvm::Ref<Node> tail();
    void addTail(jvm::Ref<Node> node);
    void addHead(jvm::Ref<Node> node);
    jvm::Ref<Node> prev();
    jvm::Ref<Node> removeHead();
    jvm::Ref<Node> next();
    jvm::Ref<Node> head();
};

} // namespace rt4

#endif
