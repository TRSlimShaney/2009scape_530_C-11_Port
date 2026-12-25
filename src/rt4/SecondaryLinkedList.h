#ifndef RT4_SECONDARYLINKEDLIST_H
#define RT4_SECONDARYLINKEDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class SecondaryNode;

class SecondaryLinkedList : public jvm::JObject {
public:
    jvm::Ref<SecondaryNode> cursor;
    jvm::Ref<SecondaryNode> sentinel;

    SecondaryLinkedList();
    virtual ~SecondaryLinkedList();

    static void insertAfter(jvm::Ref<SecondaryNode> after, jvm::Ref<SecondaryNode> node);
    int size();
    jvm::Ref<SecondaryNode> head();
    jvm::Ref<SecondaryNode> removeHead();
    jvm::Ref<SecondaryNode> next();
    void addTail(jvm::Ref<SecondaryNode> node);
    void clear();
};

} // namespace rt4

#endif
