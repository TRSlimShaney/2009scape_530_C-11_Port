#include "graphics/PerlinNoise.h"

#include "core/Arithmetic.h"
#include "core/MathUtils.h"

namespace rt4 {

int PerlinNoise::getTileHeight(int x, int y) {
    int height = ((interpolatedNoise(4, y + 45365, x - -91923) + ((interpolatedNoise(2, y + 10294, x + 37821) - 128) >> 1)) + ((interpolatedNoise(1, y, x) + -128) >> 2)) - 128;
    height = truncToInt((double)height * 0.3) + 35;
    if (height < 10) {
        height = 10;
    } else if (height > 60) {
        height = 60;
    }
    return height;
}

int PerlinNoise::interpolatedNoise(int frequency, int x, int y) {
    int gridX = divide(x, frequency);
    int gridY = divide(y, frequency);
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
    int corners = ((noise(x - 1, y + -1) + noise(x + 1, y + -1)) + noise(x + -1, y - -1)) + noise(x + 1, y - -1);
    int sides = ((noise(x - 1, y) + noise(x + 1, y)) + noise(x, y + -1)) + noise(x, y + 1);
    int center = noise(x, y);
    return sides / 8 + corners / 16 + center / 4;
}

int PerlinNoise::interpolate(int a, int b, int t, int scale) {
    int weight = (65536 - MathUtils::cos[divide(t * 1024, scale)]) >> 1;
    return ((a * (65536 - weight)) >> 16) + ((b * weight) >> 16);
}

int PerlinNoise::noise(int x, int y) {
    const Wrapping n = Wrapping(y) * 57 + x;
    const Wrapping hash = n ^ (n << 13);
    int result = 2147483647 & ((hash * hash * 15731 + 789221) * hash + 1376312589);
    return (result >> 19) & 0xFF;
}

} // namespace rt4
