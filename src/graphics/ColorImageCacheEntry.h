#ifndef RT4_COLORIMAGECACHEENTRY_H
#define RT4_COLORIMAGECACHEENTRY_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class ColorImageCacheEntry : public Node {
public:
    int index{};
    int row{};

    ColorImageCacheEntry(int row, int index);
};

} // namespace rt4

#endif
