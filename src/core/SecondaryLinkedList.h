#ifndef RT4_SECONDARYLINKEDLIST_H
#define RT4_SECONDARYLINKEDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class SecondaryNode;

class SecondaryLinkedList : public jvm::JObject {
public:
    Ref<SecondaryNode> cursor;
    Ref<SecondaryNode> sentinel;

    SecondaryLinkedList();
    virtual ~SecondaryLinkedList();

    static void insertAfter(Ref<SecondaryNode> after, Ref<SecondaryNode> node);
    int size();
    Ref<SecondaryNode> head();
    Ref<SecondaryNode> removeHead();
    Ref<SecondaryNode> next();
    void addTail(Ref<SecondaryNode> node);
    void clear();
};

} // namespace rt4

#endif
