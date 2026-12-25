#include "rt4/ColorImageCacheEntry.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

ColorImageCacheEntry::ColorImageCacheEntry(int row, int index) {
    this->index = index;
    this->row = row;
}

ColorImageCacheEntry::~ColorImageCacheEntry() {
}

} // namespace rt4
