#ifndef RT4_MONOCHROMEIMAGECACHEENTRY_H
#define RT4_MONOCHROMEIMAGECACHEENTRY_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class MonochromeImageCacheEntry : public Node {
public:
    int row{};
    int index{};

    MonochromeImageCacheEntry(int index, int row);
};

} // namespace rt4

#endif
