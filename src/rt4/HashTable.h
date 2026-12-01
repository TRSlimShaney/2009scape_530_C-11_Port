// rt4/HashTable.java -> C++11. Hand-ported.
#ifndef RT4_HASHTABLE_H
#define RT4_HASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class Node;

// client!sc
class HashTable : public jvm::JObject {  // Java class
public:
    jvm::Ref<Node> getCursor;  // client!sc.q Lclient!ab;
    jlong lastGetKey{};  // client!sc.u J
    jvm::Ref<Node> iteratorCursor;  // client!sc.C Lclient!ab;
    jint iteratorIndex = 0;  // client!sc.F I
    jvm::JArray<jvm::Ref<Node> > nodes;  // client!sc.c [Lclient!ab;
    jint bucketCount{};  // client!sc.h I

    explicit HashTable(jint size);  // client!sc.<init> (I)V
    virtual ~HashTable();

    void clear();  // client!sc.a (I)V
    jvm::Ref<Node> head();  // client!sc.c (I)Lclient!ab;
    jvm::Ref<Node> next();  // client!sc.d (I)Lclient!ab;
    void put(jvm::Ref<Node> node, jlong key);  // client!sc.a (ILclient!ab;J)V
    jvm::Ref<Node> get(jlong key);  // client!sc.a (JI)Lclient!ab;
    jint size();  // client!sc.e (I)I
    jint toArray(jvm::JArray<jvm::Ref<Node> > dest);  // client!sc.a ([Lclient!ab;I)I
    jvm::Ref<Node> nextWithKey();  // client!sc.f (I)Lclient!ab;
    jint getBucketCount();  // client!sc.g (I)I
};

} // namespace rt4

#endif
