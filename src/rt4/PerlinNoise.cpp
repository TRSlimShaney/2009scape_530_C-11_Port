#include "rt4/PerlinNoise.h"

#include "rt4/MathUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

PerlinNoise::PerlinNoise() {
}

PerlinNoise::~PerlinNoise() {
}

int PerlinNoise::getTileHeight(int x, int y) {
    int height = [&]() -> int { int seq2 = [&]() -> int { int seq1 = interpolatedNoise(4, y + 45365, x - -91923); return seq1 + ((interpolatedNoise(2, y + 10294, x + 37821) - 128) >> 1); }(); return seq2 + ((interpolatedNoise(1, y, x) + -128) >> 2); }() - 128;
    height = jvm::d2i(((double)height * 0.3)) + 35;
    if (height < 10) {
        height = 10;
    } else if (height > 60) {
        height = 60;
    }
    return height;
}

int PerlinNoise::interpolatedNoise(int frequency, int x, int y) {
    int gridX = jvm::idiv(x, frequency);
    int gridY = jvm::idiv(y, frequency);
    int fracY = y & (frequency - 1);
    int fracX = (frequency - 1) & x;
    int n00 = smoothNoise(gridX, gridY);
    int n10 = smoothNoise(gridX + 1, gridY);
    int n01 = smoothNoise(gridX, gridY + 1);
    int n11 = smoothNoise(gridX + 1, gridY + 1);
    int interpX0 = interpolate(n00, n10, fracX, frequency);
    int interpX1 = interpolate(n01, n11, fracX, frequency);
    return interpolate(interpX0, interpX1, fracY, frequency);
}

int PerlinNoise::smoothNoise(int x, int y) {
    int corners = [&]() -> int { int seq3 = [&]() -> int { int seq2 = [&]() -> int { int seq1 = noise(x - 1, y + -1); return seq1 + noise(x + 1, y + -1); }(); return seq2 + noise(x + -1, y - -1); }(); return seq3 + noise(x + 1, y - -1); }();
    int sides = [&]() -> int { int seq6 = [&]() -> int { int seq5 = [&]() -> int { int seq4 = noise(x - 1, y); return seq4 + noise(x + 1, y); }(); return seq5 + noise(x, y + -1); }(); return seq6 + noise(x, y + 1); }();
    int center = noise(x, y);
    return sides / 8 + corners / 16 + center / 4;
}

int PerlinNoise::interpolate(int a, int b, int t, int scale) {
    int weight = (65536 - MathUtils::cos[jvm::idiv(t * 1024, scale)]) >> 1;
    return ((a * (65536 - weight)) >> 16) + ((b * weight) >> 16);
}

int PerlinNoise::noise(int x, int y) {
    int n = y * 57 + x;
    int hash = n ^ (n << 13);
    int result = 2147483647 & ((hash * hash * 15731 + 789221) * hash + 1376312589);
    return (result >> 19) & 0xFF;
}

} // namespace rt4
