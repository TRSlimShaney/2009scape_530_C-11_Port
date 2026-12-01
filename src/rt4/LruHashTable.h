// rt4/LruHashTable.java -> C++11. Hand-ported.
#ifndef RT4_LRUHASHTABLE_H
#define RT4_LRUHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class Node;
class SecondaryLinkedList;
class SecondaryNode;

// client!gn
class LruHashTable : public jvm::JObject {  // Java class
public:
    jvm::Ref<SecondaryNode> sentinel;  // client!gn.l Lclient!rg;
    jvm::Ref<SecondaryLinkedList> queue;  // client!gn.s Lclient!ce;
    jint available{};  // client!gn.u I
    jint capacity{};  // client!gn.r I
    jvm::Ref<HashTable> table;  // client!gn.q Lclient!sc;

    explicit LruHashTable(jint capacity);  // client!gn.<init> (I)V
    virtual ~LruHashTable();

    jvm::Ref<SecondaryNode> get(jlong key);  // client!gn.a (JI)Lclient!rg;
    jvm::Ref<Node> head();  // client!gn.a (I)Lclient!ab;
    void put(jvm::Ref<SecondaryNode> node, jlong key);  // client!gn.a (Lclient!rg;JB)V
    jvm::Ref<Node> next();  // client!gn.b (I)Lclient!ab;
    void clear();  // client!gn.c (I)V
};

} // namespace rt4

#endif
