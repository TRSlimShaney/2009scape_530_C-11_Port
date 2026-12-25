#ifndef RT4_MATHUTILS_H
#define RT4_MATHUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class MathUtils {
public:
    static Array<int> sin;
    static Array<int> reciprical16;
    static Array<int> reciprical15;
    static Array<int> cos;

    static int clamp(int min_, int max_, int value);

    static void clinit();
};

} // namespace rt4

#endif
