// Not in the original: fills a TriangleList as the graphics chip of a PlayStation 2 would, to see how SD looks there and that
// the list has all that the chip needs. A corner has a red, green and blue of its own, and what is between is mixed from
// those; Rasteriser mixes places in the game's palette. A texture's place is right at every pixel, not every eighth.
// What it doesn't do: the chip's speed, and textures and pictures with fewer than 24 bits.
#ifndef RT4_CHIPFILLER_H
#define RT4_CHIPFILLER_H

#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/TriangleList.h"

namespace rt4 {

class ChipFiller {
public:
    // A corner as the chip takes it. s / q and t / q are the place in the texture, from 0 to 1; it repeats.
    struct Vertex {
        float x, y;
        float red, green, blue;  // up to 255; with a texture 128 leaves it as light as it is
        float s, t, q;
        float near;  // 1 / how far away it is
    };
    static void convert(const TriangleList::Triangle& triangle, ArrayView<const int> palette, int centerX, int centerY, Vertex (&to)[3]);

    struct Picture {
        int* pixels;  // of its corner
        int stride, width, height;
        int centerX, centerY;
    };
    struct Texture {
        const int* texels = nullptr;  // null: none
        const uint8_t* places = nullptr;  // among these, if there are any (Texels)
        int size = 0;
        bool opaque = true;  // or 0 is see-through
    };
    void fill(const Picture& picture, const TriangleList::Triangle& triangle, const Texture& texture, ArrayView<const int> palette);

    // The triangle's corners, or more if some of it is out of the chip's reach and cut off
    const std::vector<Vertex>& outline(const Picture& picture, const TriangleList::Triangle& triangle, ArrayView<const int> palette);

    int pixels = 0;  // filled so far
    bool usesDepth = false;
    void clearDepths(int size) { depths_.assign((size_t)size, 0); }
    int cut = 0;     // triangles that reached outside the 4096 x 4096 the chip knows

private:
    std::vector<Vertex> corners_, before_;
    std::vector<uint32_t> depths_;  // of each pixel, with 24 bits: the larger the nearer

    bool cutToReach(const Picture& picture);
    void fill(const Picture& picture, const Vertex& a, const Vertex& b, const Vertex& c, const Texture& texture, int alpha, bool shaded, bool leavesDepth);
};

} // namespace rt4

#endif
