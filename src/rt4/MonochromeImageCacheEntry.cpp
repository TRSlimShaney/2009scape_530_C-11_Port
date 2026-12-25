#include "rt4/MonochromeImageCacheEntry.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MonochromeImageCacheEntry::MonochromeImageCacheEntry(int index, int row) {
    this->row = row;
    this->index = index;
}

MonochromeImageCacheEntry::~MonochromeImageCacheEntry() {
}

} // namespace rt4
