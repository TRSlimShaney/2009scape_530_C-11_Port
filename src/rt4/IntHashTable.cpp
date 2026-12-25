#include "rt4/IntHashTable.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

IntHashTable::IntHashTable(jvm::JArray<int> keys) {
    int capacity;
    for (capacity = 1; capacity <= (keys.length() >> 1) + keys.length(); capacity <<= 1) {
    }
    table = JArray<int>(capacity + capacity);
    int i;
    for (i = 0; i < capacity + capacity; i++) {
        table[i] = -1;
    }
    i = 0;
    while (keys.length() > i) {
        int slot;
        for (slot = (capacity - 1) & keys[i]; table[slot + slot + 1] != -1; slot = (capacity - 1) & (slot + 1)) {
        }
        table[slot + slot] = keys[i];
        table[slot + slot + 1] = i++;
    }
}

IntHashTable::~IntHashTable() {
}

int IntHashTable::get(int key) {
    int mask = (table.length() >> 1) - 1;
    int slot = mask & key;
    while (true) {
        int value = table[slot + slot + 1];
        if (value == -1) {
            return -1;
        }
        if (key == table[slot + slot]) {
            return value;
        }
        slot = (slot + 1) & mask;
    }
}

} // namespace rt4
