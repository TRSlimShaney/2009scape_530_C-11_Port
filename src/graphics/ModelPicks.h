#ifndef RT4_MODELPICKS_H
#define RT4_MODELPICKS_H

#include <cstdint>
#include <vector>

namespace rt4 {

// Which models of the scene the pointer is on, found as they are drawn
struct ModelPicks {
    bool isEnabled = false;
    int x = 0, y = 0;  // of the pointer, from the center of the view
    std::vector<int64_t> keys;
};

// What the next transformations of a model turn around
struct ModelPivot {
    int x = 0, y = 0, z = 0;
    bool isNew = false;
};

} // namespace rt4

#endif
