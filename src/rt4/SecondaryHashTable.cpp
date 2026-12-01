// rt4/SecondaryHashTable.java -> C++11. Hand-ported.
#include "rt4/SecondaryHashTable.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SecondaryHashTable ----------------------------------------------------

// client!rm.<init> (I)V
SecondaryHashTable::SecondaryHashTable(jint size) {
    this->buckets = JArray<Ref<SecondaryNode> >(size);
    for (jint i = 0; i < size; i++) {
        Ref<SecondaryNode> sentinel = this->buckets[i] = jnew<SecondaryNode>();
        sentinel->secondaryPrev = sentinel.get();
        sentinel->secondaryNext = sentinel;
    }
}

SecondaryHashTable::~SecondaryHashTable() {
    // break each bucket's ring (see LinkedList::~LinkedList)
    for (jint i = 0; i < this->buckets.length(); i++) {
        Ref<SecondaryNode> sentinel = this->buckets[i];
        while (sentinel->secondaryNext != sentinel) sentinel->secondaryNext->unlinkSecondary();
        sentinel->secondaryNext = nullptr;
        sentinel->secondaryPrev = nullptr;
    }
}


} // namespace rt4
