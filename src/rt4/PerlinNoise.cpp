// rt4/PerlinNoise.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PerlinNoise.h"

#include "rt4/MathUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PerlinNoise -----------------------------------------------------------

PerlinNoise::PerlinNoise() {
}

PerlinNoise::~PerlinNoise() {
}

// client!fc.a (III)I
jint PerlinNoise::getTileHeight(jint x, jint y) {
    jint height = [&]() -> jint { jint seq2 = [&]() -> jint { jint seq1 = PerlinNoise::interpolatedNoise(4, y + 45365, x - -91923); return seq1 + ((PerlinNoise::interpolatedNoise(2, y + 10294, x + 37821) - 128) >> 1); }(); return seq2 + ((PerlinNoise::interpolatedNoise(1, y, x) + -128) >> 2); }() - 128;
    height = jvm::d2i(((jdouble)height * 0.3)) + 35;
    if (height < 10) {
        height = 10;
    } else if (height > 60) {
        height = 60;
    }
    return height;
}

// client!ja.a (IIII)I
jint PerlinNoise::interpolatedNoise(jint frequency, jint x, jint y) {
    jint gridX = jvm::idiv(x, frequency);
    jint gridY = jvm::idiv(y, frequency);
    jint fracY = y & (frequency - 1);
    jint fracX = (frequency - 1) & x;
    jint n00 = PerlinNoise::smoothNoise(gridX, gridY);
    jint n10 = PerlinNoise::smoothNoise(gridX + 1, gridY);
    jint n01 = PerlinNoise::smoothNoise(gridX, gridY + 1);
    jint n11 = PerlinNoise::smoothNoise(gridX + 1, gridY + 1);
    jint interpX0 = PerlinNoise::interpolate(n00, n10, fracX, frequency);
    jint interpX1 = PerlinNoise::interpolate(n01, n11, fracX, frequency);
    return PerlinNoise::interpolate(interpX0, interpX1, fracY, frequency);
}

// client!bn.a (IIB)I
jint PerlinNoise::smoothNoise(jint x, jint y) {
    jint corners = [&]() -> jint { jint seq3 = [&]() -> jint { jint seq2 = [&]() -> jint { jint seq1 = PerlinNoise::noise(x - 1, y + -1); return seq1 + PerlinNoise::noise(x + 1, y + -1); }(); return seq2 + PerlinNoise::noise(x + -1, y - -1); }(); return seq3 + PerlinNoise::noise(x + 1, y - -1); }();
    jint sides = [&]() -> jint { jint seq6 = [&]() -> jint { jint seq5 = [&]() -> jint { jint seq4 = PerlinNoise::noise(x - 1, y); return seq4 + PerlinNoise::noise(x + 1, y); }(); return seq5 + PerlinNoise::noise(x, y + -1); }(); return seq6 + PerlinNoise::noise(x, y + 1); }();
    jint center = PerlinNoise::noise(x, y);
    return sides / 8 + corners / 16 + center / 4;
}

// client!nh.a (IIIII)I
jint PerlinNoise::interpolate(jint a, jint b, jint t, jint scale) {
    jint weight = (65536 - MathUtils::cos[jvm::idiv(t * 1024, scale)]) >> 1;
    return ((a * (65536 - weight)) >> 16) + ((b * weight) >> 16);
}

// client!km.b (III)I
jint PerlinNoise::noise(jint x, jint y) {
    jint n = y * 57 + x;
    jint hash = n ^ (n << 13);
    jint result = 2147483647 & ((hash * hash * 15731 + 789221) * hash + 1376312589);
    return (result >> 19) & 0xFF;
}


} // namespace rt4
