// Whether the fast loops over vertices (graphics/VertexLoops.h) do the same as the plain ones, for test_core and on a PlayStation 2
#ifndef RT4_TESTS_VERTEXCHECK_H
#define RT4_TESTS_VERTEXCHECK_H

#include <algorithm>
#include <cstdint>
#include <vector>

#include "graphics/VertexLoops.h"

inline int wrongVertexLoops() {
    using namespace rt4::vertexloops;
    uint32_t seed = 99;
    int wrong = 0;
    for (int count = 0; count < 70; count++) {
        const int start = count % 3;  // not only where memory begins
        const int most = count % 2 == 0 ? 400 : 20000;
        std::vector<int> axes[3];
        for (std::vector<int>& axis : axes) {
            for (int i = 0; i < start + count; i++) {
                seed = seed * 1103515245u + 12345u;
                axis.push_back((int)((seed >> 12) % (uint32_t)(2 * most + 1)) - most);
            }
        }
        const int *const x = axes[0].data() + start, *const y = axes[1].data() + start, *const z = axes[2].data() + start;
        Extent fast, plain = {{32767, 32767, 32767}, {-32768, -32768, -32768}, 0, 0};
        measure(x, y, z, count, fast);
        measurePlainly(x, y, z, count, plain);
        if (!std::equal(fast.lowest, fast.lowest + 3, plain.lowest) || !std::equal(fast.highest, fast.highest + 3, plain.highest) || fast.radius != plain.radius || fast.reach != plain.reach) wrong++;
        std::vector<uint64_t> packed((size_t)count + 1, 7), right((size_t)count + 1, 7);  // and nothing after them
        pack(x, y, z, count, packed.data());
        packPlainly(x, y, z, count, right.data());
        if (packed != right) wrong++;
        measure(packed.data(), count, fast);
        if (!std::equal(fast.lowest, fast.lowest + 3, plain.lowest) || !std::equal(fast.highest, fast.highest + 3, plain.highest) || fast.radius != plain.radius || fast.reach != plain.reach) wrong++;
    }
    return wrong;
}

#endif
