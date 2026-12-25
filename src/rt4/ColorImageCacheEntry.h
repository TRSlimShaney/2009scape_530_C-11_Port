#ifndef RT4_COLORIMAGECACHEENTRY_H
#define RT4_COLORIMAGECACHEENTRY_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class ColorImageCacheEntry : public Node {
public:
    int index{};
    int row{};

    ColorImageCacheEntry(int row, int index);
    virtual ~ColorImageCacheEntry();

};

} // namespace rt4

#endif
