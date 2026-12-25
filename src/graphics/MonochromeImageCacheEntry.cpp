#include "graphics/MonochromeImageCacheEntry.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

MonochromeImageCacheEntry::MonochromeImageCacheEntry(int index, int row) {
    this->row = row;
    this->index = index;
}

} // namespace rt4
