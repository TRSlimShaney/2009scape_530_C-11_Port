// rt4/ColorImageCacheEntry.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ColorImageCacheEntry.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ColorImageCacheEntry --------------------------------------------------

// client!qi.<init> (II)V
ColorImageCacheEntry::ColorImageCacheEntry(jint row, jint index) {
    this->index = index;
    this->row = row;
}

ColorImageCacheEntry::~ColorImageCacheEntry() {
}


} // namespace rt4
