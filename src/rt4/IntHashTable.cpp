// rt4/IntHashTable.java -> C++11. Hand-ported.
#include "rt4/IntHashTable.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IntHashTable ----------------------------------------------------------

// client!jg.<init> ([I)V
IntHashTable::IntHashTable(jvm::JArray<jint> keys) {
    jint capacity;
    for (capacity = 1; capacity <= (keys.length() >> 1) + keys.length(); capacity <<= 1) {
    }
    this->table = JArray<jint>(capacity + capacity);
    jint i;
    for (i = 0; i < capacity + capacity; i++) {
        this->table[i] = -1;
    }
    i = 0;
    while (keys.length() > i) {
        jint slot;
        for (slot = (capacity - 1) & keys[i]; this->table[slot + slot + 1] != -1; slot = (capacity - 1) & (slot + 1)) {
        }
        this->table[slot + slot] = keys[i];
        this->table[slot + slot + 1] = i++;
    }
}

IntHashTable::~IntHashTable() {
}

// client!jg.a (II)I
jint IntHashTable::get(jint key) {
    jint mask = (this->table.length() >> 1) - 1;
    jint slot = mask & key;
    while (true) {
        jint value = this->table[slot + slot + 1];
        if (value == -1) {
            return -1;
        }
        if (key == this->table[slot + slot]) {
            return value;
        }
        slot = (slot + 1) & mask;
    }
}


} // namespace rt4
