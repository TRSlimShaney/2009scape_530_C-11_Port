// The loops of the software renderer that put a picture on the screen (SoftwareRaster::pixels). They
// stay inside its clip, and are given what to do with each pixel: put(int& target, <pixel> source).
#ifndef RT4_SOFTWAREBLIT_H
#define RT4_SOFTWAREBLIT_H

#include <algorithm>

#include "core/Arithmetic.h"
#include "client/Client.h"
#include "core/Array.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SpriteSize.h"

namespace rt4 {
namespace blit {

// Two colors, each times its weight / 256. The top byte is not part of the color: it is 255 where the red
// overflows into it.
inline int mix(int a, int weightA, int b, int weightB) {
    const Wrapping redAndBlue = Wrapping(a & 0xFF00FF) * weightA + Wrapping(b & 0xFF00FF) * weightB;
    const Wrapping green = Wrapping(a & 0xFF00) * weightA + Wrapping(b & 0xFF00) * weightB;
    return ((redAndBlue & (int)0xFF00FF00) + (green & 0xFF0000)) >> 8;
}

// source over target; alpha: 0 to 256
inline int blend(int source, int target, int alpha) { return mix(source, alpha, target, 256 - alpha); }

// color times alpha / 256, rounded down; the top byte as in mix
inline int scale(int color, int alpha) {
    return (((Wrapping(color & 0xFF00FF) * alpha) & (int)0xFF00FF00) + ((Wrapping(color & 0xFF00) * alpha) & 0xFF0000)) >> 8;
}

inline int* targetRow(Client& client, int x, int y) { return client.raster.pixels.data() + x + y * client.raster.width; }

// The part of a picture at x, y that is inside the clip
struct Clipped {
    int x, y, width, height;  // on the screen
    int left, top;            // what is cut off there

    Clipped(Client& client, int x, int y, int width, int height) {
        this->x = std::max(x, client.raster.clipLeft);
        this->y = std::max(y, client.raster.clipTop);
        this->width = std::min(x + width, client.raster.clipRight) - this->x;
        this->height = std::min(y + height, client.raster.clipBottom) - this->y;
        left = this->x - x;
        top = this->y - y;
    }
    bool empty() const { return width <= 0 || height <= 0; }
};

// source: the picture, of width by height pixels
template <typename Pixel, typename Put>
void copy(Client& client, const Pixel* source, int width, int height, int x, int y, const Put& put) {
    const Clipped area(client, x, y, width, height);
    if (area.empty()) return;
    for (int row = 0; row < area.height; row++) {
        const Pixel* from = source + (area.top + row) * width + area.left;
        int* to = targetRow(client, area.x, area.y + row);
        for (int i = 0; i < area.width; i++) put(to[i], from[i]);
    }
}

// The same with left and right changed over
template <typename Pixel, typename Put>
void copyMirrored(Client& client, const Pixel* source, int width, int height, int x, int y, const Put& put) {
    const Clipped area(client, x, y, width, height);
    if (area.empty()) return;
    for (int row = 0; row < area.height; row++) {
        const Pixel* from = source + (area.top + row) * width + width - 1 - area.left;
        int* to = targetRow(client, area.x, area.y + row);
        for (int i = 0; i < area.width; i++) put(to[i], from[-i]);
    }
}

// Only what is inside the line mask: for each row of the clip, where it starts and how long it is
template <typename Pixel, typename Put>
void copyMasked(Client& client, const Pixel* source, int width, int height, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, const Put& put) {
    const Clipped area(client, x, y, width, height);
    if (area.empty()) return;
    const int column = area.x - client.raster.clipLeft;
    for (int row = 0; row < area.height; row++) {
        const int line = area.y + row - client.raster.clipTop;
        const int first = std::max(starts[line] - column, 0);
        const int last = std::min(starts[line] + widths[line] - column, area.width);
        const Pixel* from = source + (area.top + row) * width + area.left;
        int* to = targetRow(client, area.x, area.y + row);
        for (int i = first; i < last; i++) put(to[i], from[i]);
    }
}

template <typename Pixel, typename Put>
void copyStretched(Client& client, const Pixel* source, int width, const SpriteSize::Stretched& to, const Put& put) {
    const Clipped area(client, to.x, to.y, to.width, to.height);
    if (area.empty()) return;
    const int startX = to.sourceX + to.stepX * area.left;
    int sourceY = to.sourceY + to.stepY * area.top;
    for (int row = 0; row < area.height; row++, sourceY += to.stepY) {
        const Pixel* from = source + (sourceY >> 16) * width;
        int* target = targetRow(client, area.x, area.y + row);
        int sourceX = startX;
        for (int i = 0; i < area.width; i++, sourceX += to.stepX) put(target[i], from[sourceX >> 16]);
    }
}

} // namespace blit
} // namespace rt4

#endif
