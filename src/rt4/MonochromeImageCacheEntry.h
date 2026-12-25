#ifndef RT4_MONOCHROMEIMAGECACHEENTRY_H
#define RT4_MONOCHROMEIMAGECACHEENTRY_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class MonochromeImageCacheEntry : public Node {
public:
    int row{};
    int index{};

    MonochromeImageCacheEntry(int index, int row);
    virtual ~MonochromeImageCacheEntry();

};

} // namespace rt4

#endif
