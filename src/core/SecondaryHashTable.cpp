#include "core/SecondaryHashTable.h"

#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SecondaryHashTable::SecondaryHashTable(int size) {
    buckets = JArray<Ref<SecondaryNode>>(size);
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
