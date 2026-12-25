#include "rt4/SecondaryHashTable.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SecondaryHashTable::SecondaryHashTable(int size) {
    buckets = JArray<Ref<SecondaryNode> >(size);
    for (int i = 0; i < size; i++) {
        Ref<SecondaryNode> sentinel = buckets[i] = jnew<SecondaryNode>();
        sentinel->secondaryPrev = sentinel.get();
        sentinel->secondaryNext = sentinel;
    }
}

SecondaryHashTable::~SecondaryHashTable() {
    // break each bucket's ring (see LinkedList::~LinkedList)
    for (int i = 0; i < buckets.length(); i++) {
        Ref<SecondaryNode> sentinel = buckets[i];
        while (sentinel->secondaryNext != sentinel) sentinel->secondaryNext->unlinkSecondary();
        sentinel->secondaryNext = nullptr;
        sentinel->secondaryPrev = nullptr;
    }
}

} // namespace rt4
