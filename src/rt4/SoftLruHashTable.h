// rt4/SoftLruHashTable.java -> C++11. Hand-ported.
#ifndef RT4_SOFTLRUHASHTABLE_H
#define RT4_SOFTLRUHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class SecondaryLinkedList;

// client!n
class SoftLruHashTable : public jvm::JObject {  // Java class
public:
    jvm::Ref<SecondaryLinkedList> queue;  // client!n.k Lclient!ce;
    jint capacity{};  // client!n.m I
    jint available{};  // client!n.g I
    jvm::Ref<HashTable> table;  // client!n.n Lclient!sc;

    explicit SoftLruHashTable(jint capacity);  // client!n.<init> (I)V
    virtual ~SoftLruHashTable();

    void put(jvm::Ref<jvm::JObject> value, jlong key);  // client!n.a (BLjava/lang/Object;J)V
    void remove(jlong key);  // client!n.a (JB)V
    jint size();  // client!n.a (I)I
    void clean(jint maxAge);  // client!n.c (II)V
    void removeSoft();  // client!n.b (B)V
    void clear();  // client!n.c (I)V
    jvm::Ref<jvm::JObject> get(jlong key);  // client!n.b (JB)Ljava/lang/Object;
};

} // namespace rt4

#endif
