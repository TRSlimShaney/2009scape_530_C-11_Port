// rt4/LinkedList.java -> C++11. Hand-ported.
#ifndef RT4_LINKEDLIST_H
#define RT4_LINKEDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;

// client!ih
class LinkedList : public jvm::JObject {  // Java class
public:
    jvm::Ref<Node> iteratorCursor;  // client!ih.p Lclient!ab;
    jvm::Ref<Node> sentinel;  // client!ih.m Lclient!ab;

    LinkedList();  // client!ih.<init> ()V
    virtual ~LinkedList();

    void clear();  // client!ih.a (I)V
    jvm::Ref<Node> tail();  // client!ih.b (I)Lclient!ab;
    void addTail(jvm::Ref<Node> node);  // client!ih.a (ZLclient!ab;)V
    void addHead(jvm::Ref<Node> node);  // client!ih.a (ILclient!ab;)V
    jvm::Ref<Node> prev();  // client!ih.d (I)Lclient!ab;
    jvm::Ref<Node> removeHead();  // client!ih.a (B)Lclient!ab;
    jvm::Ref<Node> next();  // client!ih.e (I)Lclient!ab;
    jvm::Ref<Node> head();  // client!ih.f (I)Lclient!ab;
};

} // namespace rt4

#endif
