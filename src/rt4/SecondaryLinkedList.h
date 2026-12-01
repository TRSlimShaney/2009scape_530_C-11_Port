// rt4/SecondaryLinkedList.java -> C++11. Hand-ported.
#ifndef RT4_SECONDARYLINKEDLIST_H
#define RT4_SECONDARYLINKEDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class SecondaryNode;

// client!ce
class SecondaryLinkedList : public jvm::JObject {  // Java class
public:
    jvm::Ref<SecondaryNode> cursor;  // client!ce.n Lclient!rg;
    jvm::Ref<SecondaryNode> sentinel;  // client!ce.l Lclient!rg;

    SecondaryLinkedList();  // client!ce.<init> ()V
    virtual ~SecondaryLinkedList();

    static void insertAfter(jvm::Ref<SecondaryNode> after, jvm::Ref<SecondaryNode> node);  // client!gk.a (Lclient!rg;Lclient!rg;B)V
    jint size();  // client!ce.a (I)I
    jvm::Ref<SecondaryNode> head();  // client!ce.b (B)Lclient!rg;
    jvm::Ref<SecondaryNode> removeHead();  // client!ce.b (I)Lclient!rg;
    jvm::Ref<SecondaryNode> next();  // client!ce.c (I)Lclient!rg;
    void addTail(jvm::Ref<SecondaryNode> node);  // client!ce.a (Lclient!rg;B)V
    void clear();  // client!ce.d (I)V
};

} // namespace rt4

#endif
