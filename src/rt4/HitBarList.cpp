#include "rt4/HitBarList.h"

#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> HitBarList::hitBars;

HitBarList::HitBarList() {
}

HitBarList::~HitBarList() {
}

// static initializers, in Java's textual order
void HitBarList::clinit() {
    hitBars = jnew<SoftLruHashTable>(4);
}

} // namespace rt4
