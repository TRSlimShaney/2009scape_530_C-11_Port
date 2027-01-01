// Not in the original: the loops that go over every vertex of a model that moves, for each picture. A PlayStation 2 does four
// vertices at a time with the processor's wide registers; the results are the same.
#ifndef RT4_VERTEXLOOPS_H
#define RT4_VERTEXLOOPS_H

#include <cstdint>

namespace rt4 {
namespace vertexloops {

struct Extent {
    int lowest[3], highest[3];  // of x, y and z
    int radius, reach;          // squared: from the y axis, and from the middle
};
void measure(const int* x, const int* y, const int* z, int count, Extent& to);

// x, y, z and 0 of each, in 16 bits
void pack(const int* x, const int* y, const int* z, int count, uint64_t* to);

// The same for vertices that are like that already
void measure(const uint64_t* vertices, int count, Extent& to);
void unpack(const uint64_t* vertices, int count, int* x, int* y, int* z);

// One after the other on every computer: for what is left over, and to compare
void measurePlainly(const int* x, const int* y, const int* z, int count, Extent& to);  // what "to" has already counts, too
void measurePlainly(const uint64_t* vertices, int count, Extent& to);
void packPlainly(const int* x, const int* y, const int* z, int count, uint64_t* to);

} // namespace vertexloops
} // namespace rt4

#endif
