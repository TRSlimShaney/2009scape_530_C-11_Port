// rt4/MathUtils.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MathUtils.h"

#include <algorithm>
#include <cmath>

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MathUtils -------------------------------------------------------------

jvm::JArray<jint> MathUtils::sin;
jvm::JArray<jint> MathUtils::reciprical16;
jvm::JArray<jint> MathUtils::reciprical15;
jvm::JArray<jint> MathUtils::cos;

MathUtils::MathUtils() {
}

MathUtils::~MathUtils() {
}

jint MathUtils::clamp(jint min_, jint max_, jint value) {
    return std::max<jint>(min_, std::min<jint>(max_, value));
}

// static initializers, in Java's textual order
void MathUtils::clinit() {
    sin = jvm::JArray<jint>(2048);
    reciprical16 = jvm::JArray<jint>(2048);
    reciprical15 = jvm::JArray<jint>(512);
    cos = jvm::JArray<jint>(2048);
    {
        jint i = 0;
        for (i = 1; i < 512; i++) {
            MathUtils::reciprical15[i] = jvm::idiv(32768, i);
        }
        for (i = 1; i < 2048; i++) {
            MathUtils::reciprical16[i] = jvm::idiv(65536, i);
        }
        for (i = 0; i < 2048; i++) {
            MathUtils::sin[i] = jvm::d2i((std::sin((jdouble)i * 0.0030679615) * 65536.0));
            MathUtils::cos[i] = jvm::d2i((std::cos((jdouble)i * 0.0030679615) * 65536.0));
        }
    }
}


} // namespace rt4
