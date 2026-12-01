// rt4/HashTableIterator.java -> C++11. Hand-ported.
#ifndef RT4_HASHTABLEITERATOR_H
#define RT4_HASHTABLEITERATOR_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class Node;

// client!l
class HashTableIterator : public jvm::JObject {  // Java class
public:
    jvm::Ref<Node> cursor;  // client!l.a Lclient!ab;
    jint bucketIndex = 0;  // client!l.c I
    jvm::Ref<HashTable> table;  // client!l.e Lclient!sc;

    explicit HashTableIterator(jvm::Ref<HashTable> table);  // client!l.<init> (Lclient!sc;)V
    virtual ~HashTableIterator();

    jvm::Ref<Node> next();  // client!l.a (I)Lclient!ab;
    jvm::Ref<Node> first();  // client!l.a (B)Lclient!ab;
};

} // namespace rt4

#endif
