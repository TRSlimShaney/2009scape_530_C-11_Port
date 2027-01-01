#include "graphics/VertexLoops.h"

#include <algorithm>

#include "core/Arithmetic.h"

namespace rt4 {
namespace vertexloops {

void measurePlainly(const int* xs, const int* ys, const int* zs, int count, Extent& to) {
    int minX = to.lowest[0], minY = to.lowest[1], minZ = to.lowest[2];
    int maxX = to.highest[0], maxY = to.highest[1], maxZ = to.highest[2];
    int radius = to.radius, reach = to.reach;
    for (int i = 0; i < count; i++) {
        const int x = xs[i], y = ys[i], z = zs[i];
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
        minZ = std::min(minZ, z);
        maxZ = std::max(maxZ, z);
        const Wrapping distance = Wrapping(x) * x + Wrapping(z) * z;
        radius = std::max(radius, (int)distance);
        reach = std::max(reach, (int)(distance + Wrapping(y) * y));
    }
    to = {{minX, minY, minZ}, {maxX, maxY, maxZ}, radius, reach};
}

void packPlainly(const int* x, const int* y, const int* z, int count, uint64_t* to) {
    for (int i = 0; i < count; i++) to[i] = (uint64_t)(uint16_t)x[i] | (uint64_t)(uint16_t)y[i] << 16 | (uint64_t)(uint16_t)z[i] << 32;
}

void measurePlainly(const uint64_t* vertices, int count, Extent& to) {
    for (int i = 0; i < count; i++) {
        int x, y, z;
        unpack(vertices + i, 1, &x, &y, &z);
        measurePlainly(&x, &y, &z, 1, to);
    }
}

void unpack(const uint64_t* vertices, int count, int* x, int* y, int* z) {
    for (int i = 0; i < count; i++) {
        const uint64_t vertex = vertices[i];
        x[i] = (int16_t)vertex;
        y[i] = (int16_t)(vertex >> 16);
        z[i] = (int16_t)(vertex >> 32);
    }
}

#ifdef _EE

namespace {

// The registers $8 to $13 have four of each axis first, and then two vertices each in $9 and $10: x, y, z and 0 in 16 bits.
#define LOAD_FOUR_VERTICES \
        "ld $8, 0(%[x])\n\t" \
        "ld $9, 8(%[x])\n\t" \
        "ld $10, 0(%[y])\n\t" \
        "ld $11, 8(%[y])\n\t" \
        "ld $12, 0(%[z])\n\t" \
        "ld $13, 8(%[z])\n\t" \
        "addiu %[x], %[x], 16\n\t" \
        "addiu %[y], %[y], 16\n\t" \
        "addiu %[z], %[z], 16\n\t" \
        "pcpyld $8, $9, $8\n\t" \
        "pcpyld $10, $11, $10\n\t" \
        "pcpyld $12, $13, $12\n\t" \
        "ppach $8, $10, $8\n\t" \
        "ppach $12, $0, $12\n\t" \
        "pinth $8, $8, $8\n\t" \
        "pinth $12, $12, $12\n\t" \
        "pextlw $9, $12, $8\n\t" \
        "pextuw $10, $12, $8\n\t"

// What measure does with those in $9 and $10
#define MEASURE_FOUR_VERTICES \
        "pminh $14, $14, $9\n\t" \
        "pmaxh $15, $15, $9\n\t" \
        "pminh $14, $14, $10\n\t" \
        "pmaxh $15, $15, $10\n\t" \
        "pexch $9, $9\n\t"  /* x, z, y and 0 */ \
        "pexch $10, $10\n\t" \
        "phmadh $9, $9, $9\n\t"  /* x * x + z * z, and y * y */ \
        "phmadh $10, $10, $10\n\t" \
        "pextlw $11, $10, $9\n\t" \
        "pextuw $13, $10, $9\n\t" \
        "pcpyld $12, $13, $11\n\t" \
        "pcpyud $13, $11, $13\n\t" \
        "paddw $13, $13, $12\n\t" \
        "pmaxw $24, $24, $12\n\t"

bool canLoad(const int* x, const int* y, const int* z) { return ((reinterpret_cast<uintptr_t>(x) | reinterpret_cast<uintptr_t>(y) | reinterpret_cast<uintptr_t>(z)) & 7) == 0; }

struct alignas(16) Wide {
    int16_t lowest[8], highest[8];  // x, y, z and 0, twice
    int radius[4], reach[4];
};

} // namespace

// Not inline, so that the machine code can be looked at by itself.
__attribute__((noinline)) void measureFours(const int* x, const int* y, const int* z, const int* end, Wide* all) {
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        "lq $14, 0(%[all])\n\t"
        "lq $15, 16(%[all])\n\t"
        "lq $24, 32(%[all])\n\t"
        "lq $25, 48(%[all])\n"
        "1:\n\t"
        LOAD_FOUR_VERTICES
        MEASURE_FOUR_VERTICES
        "bne %[x], %[end], 1b\n\t"
        "pmaxw $25, $25, $13\n\t"
        "sq $14, 0(%[all])\n\t"
        "sq $15, 16(%[all])\n\t"
        "sq $24, 32(%[all])\n\t"
        "sq $25, 48(%[all])\n\t"
        ".set pop"
        : [x] "+r"(x), [y] "+r"(y), [z] "+r"(z)
        : [end] "r"(end), [all] "r"(all)
        : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "hi", "lo", "memory");
}

__attribute__((noinline)) void measurePackedFours(const uint64_t* vertices, const uint64_t* end, Wide* all) {
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        "lq $14, 0(%[all])\n\t"
        "lq $15, 16(%[all])\n\t"
        "lq $24, 32(%[all])\n\t"
        "lq $25, 48(%[all])\n"
        "1:\n\t"
        "ld $9, 0(%[vertices])\n\t"
        "ld $11, 8(%[vertices])\n\t"
        "ld $10, 16(%[vertices])\n\t"
        "ld $13, 24(%[vertices])\n\t"
        "addiu %[vertices], %[vertices], 32\n\t"
        "pcpyld $9, $11, $9\n\t"
        "pcpyld $10, $13, $10\n\t"
        MEASURE_FOUR_VERTICES
        "bne %[vertices], %[end], 1b\n\t"
        "pmaxw $25, $25, $13\n\t"
        "sq $14, 0(%[all])\n\t"
        "sq $15, 16(%[all])\n\t"
        "sq $24, 32(%[all])\n\t"
        "sq $25, 48(%[all])\n\t"
        ".set pop"
        : [vertices] "+r"(vertices)
        : [end] "r"(end), [all] "r"(all)
        : "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "hi", "lo", "memory");
}

__attribute__((noinline)) void packFours(const int* x, const int* y, const int* z, const int* end, uint64_t* to) {
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n"
        "1:\n\t"
        LOAD_FOUR_VERTICES
        "sd $9, 0(%[to])\n\t"
        "pcpyud $9, $9, $9\n\t"
        "sd $10, 16(%[to])\n\t"
        "pcpyud $10, $10, $10\n\t"
        "sd $9, 8(%[to])\n\t"
        "sd $10, 24(%[to])\n\t"
        "bne %[x], %[end], 1b\n\t"
        "addiu %[to], %[to], 32\n\t"
        ".set pop"
        : [x] "+r"(x), [y] "+r"(y), [z] "+r"(z), [to] "+r"(to)
        : [end] "r"(end)
        : "$8", "$9", "$10", "$11", "$12", "$13", "memory");
}

namespace {

void startWide(Wide& all) {
    for (int i = 0; i < 8; i++) {
        all.lowest[i] = 32767;
        all.highest[i] = -32768;
    }
    for (int i = 0; i < 4; i++) all.radius[i] = all.reach[i] = 0;
}

void narrowDown(const Wide& all, Extent& to) {
    for (int i = 0; i < 3; i++) {
        to.lowest[i] = std::min(all.lowest[i], all.lowest[i + 4]);
        to.highest[i] = std::max(all.highest[i], all.highest[i + 4]);
    }
    to.radius = *std::max_element(all.radius, all.radius + 4);
    to.reach = *std::max_element(all.reach, all.reach + 4);
}

} // namespace

void measure(const int* x, const int* y, const int* z, int count, Extent& to) {
    to = {{32767, 32767, 32767}, {-32768, -32768, -32768}, 0, 0};
    const int fours = canLoad(x, y, z) ? count & ~3 : 0;
    if (fours != 0) {
        Wide all;
        startWide(all);
        measureFours(x, y, z, x + fours, &all);
        narrowDown(all, to);
    }
    measurePlainly(x + fours, y + fours, z + fours, count - fours, to);
}

void measure(const uint64_t* vertices, int count, Extent& to) {
    to = {{32767, 32767, 32767}, {-32768, -32768, -32768}, 0, 0};
    const int fours = count & ~3;
    if (fours != 0) {
        Wide all;
        startWide(all);
        measurePackedFours(vertices, vertices + fours, &all);
        narrowDown(all, to);
    }
    measurePlainly(vertices + fours, count - fours, to);
}

void pack(const int* x, const int* y, const int* z, int count, uint64_t* to) {
    const int fours = canLoad(x, y, z) ? count & ~3 : 0;
    if (fours != 0) packFours(x, y, z, x + fours, to);
    packPlainly(x + fours, y + fours, z + fours, count - fours, to + fours);
}

#else

void measure(const int* x, const int* y, const int* z, int count, Extent& to) {
    to = {{32767, 32767, 32767}, {-32768, -32768, -32768}, 0, 0};
    measurePlainly(x, y, z, count, to);
}

void measure(const uint64_t* vertices, int count, Extent& to) {
    to = {{32767, 32767, 32767}, {-32768, -32768, -32768}, 0, 0};
    measurePlainly(vertices, count, to);
}

void pack(const int* x, const int* y, const int* z, int count, uint64_t* to) { packPlainly(x, y, z, count, to); }

#endif

} // namespace vertexloops
} // namespace rt4
