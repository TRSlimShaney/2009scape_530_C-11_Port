// rt4/MonochromeImageCacheEntry.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MonochromeImageCacheEntry.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MonochromeImageCacheEntry ---------------------------------------------

// client!lb.<init> (II)V
MonochromeImageCacheEntry::MonochromeImageCacheEntry(jint index, jint row) {
    this->row = row;
    this->index = index;
}

MonochromeImageCacheEntry::~MonochromeImageCacheEntry() {
}


} // namespace rt4
