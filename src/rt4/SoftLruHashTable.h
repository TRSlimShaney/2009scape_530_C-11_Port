#ifndef RT4_SOFTLRUHASHTABLE_H
#define RT4_SOFTLRUHASHTABLE_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class SecondaryLinkedList;

class SoftLruHashTable : public jvm::JObject {
public:
    jvm::Ref<SecondaryLinkedList> queue;
    int capacity{};
    int available{};
    jvm::Ref<HashTable> table;

    explicit SoftLruHashTable(int capacity);
    virtual ~SoftLruHashTable();

    void put(jvm::Ref<jvm::JObject> value, int64_t key);
    void remove(int64_t key);
    int size();
    void clean(int maxAge);
    void removeSoft();
    void clear();
    jvm::Ref<jvm::JObject> get(int64_t key);
};

} // namespace rt4

#endif
