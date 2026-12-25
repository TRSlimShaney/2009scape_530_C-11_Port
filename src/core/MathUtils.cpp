#include "core/MathUtils.h"

#include <algorithm>
#include <cmath>

#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int> MathUtils::sin = Array<int>(2048);
Array<int> MathUtils::reciprical16 = Array<int>(2048);
Array<int> MathUtils::reciprical15 = Array<int>(512);
Array<int> MathUtils::cos = Array<int>(2048);

int MathUtils::clamp(int min_, int max_, int value) {
    return std::max<int>(min_, std::min<int>(max_, value));
}

void MathUtils::clinit() {
    {
        int i = 0;
        for (i = 1; i < 512; i++) {
            MathUtils::reciprical15[i] = divide(32768, i);
        }
        for (i = 1; i < 2048; i++) {
            MathUtils::reciprical16[i] = divide(65536, i);
        }
        for (i = 0; i < 2048; i++) {
            MathUtils::sin[i] = truncToInt(std::sin((double)i * 0.0030679615) * 65536.0);
            MathUtils::cos[i] = truncToInt(std::cos((double)i * 0.0030679615) * 65536.0);
        }
    }
}

} // namespace rt4
