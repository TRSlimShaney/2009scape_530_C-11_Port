#include "core/MathUtils.h"

#include <cmath>

namespace rt4 {

namespace {

const double STEP = 0.0030679615;  // as exactly as the original has it

UniqueArray<int> table(int size, int (*entry)(int)) {
    UniqueArray<int> entries(size);
    for (int i = 0; i < size; i++) entries[i] = entry(i);
    return entries;
}

} // namespace

const UniqueArray<int> MathUtils::sin = table(2048, [](int i) { return (int)(std::sin(i * STEP) * 65536.0); });
const UniqueArray<int> MathUtils::cos = table(2048, [](int i) { return (int)(std::cos(i * STEP) * 65536.0); });
const UniqueArray<int> MathUtils::reciprocal16 = table(2048, [](int i) { return i == 0 ? 0 : 65536 / i; });
const UniqueArray<int> MathUtils::reciprocal15 = table(512, [](int i) { return i == 0 ? 0 : 32768 / i; });

} // namespace rt4
