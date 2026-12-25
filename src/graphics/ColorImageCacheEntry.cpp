#include "graphics/ColorImageCacheEntry.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ColorImageCacheEntry::ColorImageCacheEntry(int row, int index) {
    this->index = index;
    this->row = row;
}

} // namespace rt4
