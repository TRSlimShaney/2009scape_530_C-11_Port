#include "rt4/MathUtils.h"

#include <algorithm>
#include <cmath>

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> MathUtils::sin;
jvm::JArray<int> MathUtils::reciprical16;
jvm::JArray<int> MathUtils::reciprical15;
jvm::JArray<int> MathUtils::cos;

MathUtils::MathUtils() {
}

MathUtils::~MathUtils() {
}

int MathUtils::clamp(int min_, int max_, int value) {
    return std::max<int>(min_, std::min<int>(max_, value));
}

// static initializers, in Java's textual order
void MathUtils::clinit() {
    sin = jvm::JArray<int>(2048);
    reciprical16 = jvm::JArray<int>(2048);
    reciprical15 = jvm::JArray<int>(512);
    cos = jvm::JArray<int>(2048);
    {
        int i = 0;
        for (i = 1; i < 512; i++) {
            MathUtils::reciprical15[i] = jvm::idiv(32768, i);
        }
        for (i = 1; i < 2048; i++) {
            MathUtils::reciprical16[i] = jvm::idiv(65536, i);
        }
        for (i = 0; i < 2048; i++) {
            MathUtils::sin[i] = jvm::d2i((std::sin((double)i * 0.0030679615) * 65536.0));
            MathUtils::cos[i] = jvm::d2i((std::cos((double)i * 0.0030679615) * 65536.0));
        }
    }
}

} // namespace rt4
