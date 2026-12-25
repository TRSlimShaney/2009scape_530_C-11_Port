#ifndef RT4_MATHUTILS_H
#define RT4_MATHUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class MathUtils {
public:
    static JArray<int> sin;
    static JArray<int> reciprical16;
    static JArray<int> reciprical15;
    static JArray<int> cos;

    static int clamp(int min_, int max_, int value);

    static void clinit();
};

} // namespace rt4

#endif
