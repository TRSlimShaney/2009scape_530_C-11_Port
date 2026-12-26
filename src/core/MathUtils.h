#ifndef RT4_MATHUTILS_H
#define RT4_MATHUTILS_H

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

// Tables for arithmetic with integers. A full circle is 2048.
class MathUtils {
public:
    static const UniqueArray<int> sin;  // times 65536
    static const UniqueArray<int> cos;
    static const UniqueArray<int> reciprocal16;  // 65536 / i, for i below 2048
    static const UniqueArray<int> reciprocal15;  // 32768 / i, for i below 512
};

} // namespace rt4

#endif
