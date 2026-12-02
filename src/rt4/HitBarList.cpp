// rt4/HitBarList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/HitBarList.h"

#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- HitBarList ------------------------------------------------------------

jvm::Ref<SoftLruHashTable> HitBarList::hitBars;

HitBarList::HitBarList() {
}

HitBarList::~HitBarList() {
}

// static initializers, in Java's textual order
void HitBarList::clinit() {
    hitBars = jvm::jnew<SoftLruHashTable>(4);
}


} // namespace rt4
