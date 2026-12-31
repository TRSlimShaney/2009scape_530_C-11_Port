#ifndef RT4_MODELPIVOT_H
#define RT4_MODELPIVOT_H

namespace rt4 {

// What the next transformations of a model turn around
struct ModelPivot {
    int x = 0, y = 0, z = 0;
    bool isNew = false;
};

} // namespace rt4

#endif
