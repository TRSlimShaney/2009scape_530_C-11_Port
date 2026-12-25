#ifndef RT4_MATHUTILS_H
#define RT4_MATHUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class MathUtils : public jvm::JObject {
public:
    static jvm::JArray<int> sin;
    static jvm::JArray<int> reciprical16;
    static jvm::JArray<int> reciprical15;
    static jvm::JArray<int> cos;

    MathUtils();
    virtual ~MathUtils();

    static int clamp(int min_, int max_, int value);

    static void clinit();
};

} // namespace rt4

#endif
