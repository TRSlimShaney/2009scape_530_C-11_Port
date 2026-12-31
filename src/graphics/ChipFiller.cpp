#include "graphics/ChipFiller.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rt4 {

namespace {

const int REACH = 2047;  // to each side of the picture's middle

float mix(float from, float to, float part) { return from + (to - from) * part; }

ChipFiller::Vertex between(const ChipFiller::Vertex& a, const ChipFiller::Vertex& b, float part) {
    return {mix(a.x, b.x, part), mix(a.y, b.y, part), mix(a.red, b.red, part), mix(a.green, b.green, part), mix(a.blue, b.blue, part),
            mix(a.s, b.s, part), mix(a.t, b.t, part), mix(a.q, b.q, part), mix(a.near, b.near, part)};
}

int toByte(double value) { return std::min(std::max((int)value, 0), 255); }

// A value that changes evenly over the triangle
struct Plane {
    double origin, perX, perY;

    double at(int x, int y) const { return origin + perX * x + perY * y; }
};

} // namespace

void ChipFiller::convert(const TriangleList::Triangle& triangle, ArrayView<const int> palette, int centerX, int centerY, Vertex (&to)[3]) {
    const bool textured = triangle.kind == TriangleList::GROUND_TEXTURE || triangle.kind == TriangleList::MODEL_TEXTURE;
    for (int i = 0; i < 3; i++) {
        const Rasteriser::Point& corner = triangle.corners[i];
        Vertex& vertex = to[i];
        vertex = {(float)corner.x, (float)corner.y, 0, 0, 0, 0, 0, 1, corner.depth > 0 ? 16.0f / (float)corner.depth + (float)triangle.bias / 16 / 9e6f : 0};
        if (textured) {
            vertex.red = vertex.green = vertex.blue = (float)std::min(std::max(corner.color, 0), 255);
            continue;
        }
        const int rgb = triangle.kind == TriangleList::FLAT ? triangle.rgb : palette[corner.color & 0xFFFF];
        vertex.red = (float)(rgb >> 16 & 0xFF);
        vertex.green = (float)(rgb >> 8 & 0xFF);
        vertex.blue = (float)(rgb & 0xFF);
    }
    if (!textured) return;
    // As TextureMap in Rasteriser.cpp: u is a / c and v is b / c, which change evenly over the picture.
    struct Vector { double x, y, z; };
    const Vector p = {(double)triangle.p.x, (double)triangle.p.y, (double)triangle.p.z};
    const Vector mp = {p.x - triangle.m.x, p.y - triangle.m.y, p.z - triangle.m.z}, pn = {triangle.n.x - p.x, triangle.n.y - p.y, triangle.n.z - p.z};
    const auto cross = [](const Vector& a, const Vector& b) { return Vector{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; };
    const Vector a = cross(pn, p), b = cross(mp, p), c = cross(pn, mp);
    double q[3], largest = 0;
    for (int i = 0; i < 3; i++) {
        q[i] = c.z * 512 + c.x * (to[i].x - centerX) + c.y * (to[i].y - centerY);
        if (std::fabs(q[i]) > std::fabs(largest)) largest = q[i];
    }
    if (largest == 0) return;
    for (int i = 0; i < 3; i++) {
        const double x = to[i].x - centerX, y = to[i].y - centerY;
        to[i].s = (float)((a.z * 512 + a.x * x + a.y * y) / largest);
        to[i].t = (float)((b.z * 512 + b.x * x + b.y * y) / largest);
        to[i].q = (float)(q[i] / largest);
    }
}

// What reaches farther is cut off there, which is far outside the picture. False if it all fitted.
bool ChipFiller::cutToReach(const Picture& picture) {
    const float middleX = (float)(picture.width / 2), middleY = (float)(picture.height / 2);
    bool isCut = false;
    for (int side = 0; side < 4; side++) {
        const auto inside = [&](const Vertex& one) {
            return side == 0 ? one.x - middleX + REACH : side == 1 ? REACH - one.x + middleX : side == 2 ? one.y - middleY + REACH : REACH - one.y + middleY;
        };
        if (std::all_of(corners_.begin(), corners_.end(), [&](const Vertex& one) { return inside(one) >= 0; })) continue;
        isCut = true;
        before_.swap(corners_);
        corners_.clear();
        for (size_t i = 0; i < before_.size(); i++) {
            const Vertex &from = before_[i], &to = before_[(i + 1) % before_.size()];
            const float here = inside(from), there = inside(to);
            if (here >= 0) corners_.push_back(from);
            if ((here >= 0) != (there >= 0)) corners_.push_back(between(from, to, here / (here - there)));
        }
    }
    return isCut;
}

const std::vector<ChipFiller::Vertex>& ChipFiller::outline(const Picture& picture, const TriangleList::Triangle& triangle, ArrayView<const int> palette) {
    Vertex corners[3];
    convert(triangle, palette, picture.centerX, picture.centerY, corners);
    corners_.assign(corners, corners + 3);
    cut += cutToReach(picture);
    return corners_;
}

void ChipFiller::fill(const Picture& picture, const TriangleList::Triangle& triangle, const Texture& texture, ArrayView<const int> palette) {
    outline(picture, triangle, palette);
    for (size_t i = 2; i < corners_.size(); i++) fill(picture, corners_[0], corners_[i - 1], corners_[i], texture, triangle.alpha, triangle.kind != TriangleList::FLAT, triangle.alpha == 0 && !triangle.isGround);
}

// Pixels whose middle is inside, or on a left or top side. The middle is taken half a pixel to the left, which on average
// gives those that Rasteriser fills.
void ChipFiller::fill(const Picture& picture, const Vertex& a, const Vertex& b, const Vertex& c, const Texture& texture, int alpha, bool shaded, bool leavesDepth) {
    const double area = ((double)b.x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * ((double)b.y - a.y);
    if (area == 0) return;
    const auto plane = [&](float ofA, float ofB, float ofC) {
        const double ab = (double)ofB - ofA, ac = (double)ofC - ofA;
        const double perX = (ab * ((double)c.y - a.y) - ac * ((double)b.y - a.y)) / area, perY = (ac * ((double)b.x - a.x) - ab * ((double)c.x - a.x)) / area;
        return Plane{ofA - perX * a.x - perY * a.y, perX, perY};
    };
    const Plane red = plane(a.red, b.red, c.red), green = plane(a.green, b.green, c.green), blue = plane(a.blue, b.blue, c.blue);
    const Plane s = plane(a.s, b.s, c.s), t = plane(a.t, b.t, c.t), q = plane(a.q, b.q, c.q), near = plane(a.near, b.near, c.near);
    const int source = (256 - alpha) >> 1;  // of 128, as the chip has it
    const Vertex* const all[3] = {&a, &b, &c};
    const int top = std::max((int)std::ceil(std::min({a.y, b.y, c.y})), 0), bottom = std::min((int)std::ceil(std::max({a.y, b.y, c.y})), picture.height);
    for (int y = top; y < bottom; y++) {
        double left = 1e9, right = -1e9;
        for (int i = 0; i < 3; i++) {
            const Vertex *from = all[i], *to = all[(i + 1) % 3];
            if (from->y > to->y) std::swap(from, to);
            if (y < from->y || y >= to->y) continue;
            const double x = from->x + ((double)to->x - from->x) * (y - from->y) / ((double)to->y - from->y);
            left = std::min(left, x);
            right = std::max(right, x);
        }
        if (left > right) continue;
        const int start = (int)std::ceil(std::max(left - 0.5, 0.0)), end = (int)std::ceil(std::min(right - 0.5, (double)picture.width));
        int* const row = picture.pixels + y * picture.stride;
        for (int x = start; x < end; x++) {
            uint32_t depth = 0;
            uint32_t* const nearest = usesDepth ? &depths_[(size_t)(y * picture.width + x)] : nullptr;
            if (nearest != nullptr) {
                depth = (uint32_t)(std::min(std::max(near.at(x, y) * 32, 0.0), 0.999999) * 16777215);
                if (depth < *nearest) continue;
            }
            int color[3] = {(int)a.red, (int)a.green, (int)a.blue};
            if (shaded) {
                color[0] = toByte(red.at(x, y));
                color[1] = toByte(green.at(x, y));
                color[2] = toByte(blue.at(x, y));
            }
            if (texture.texels != nullptr) {
                const double divisor = q.at(x, y);
                if (divisor == 0) continue;
                const int u = (int)(int64_t)std::floor(s.at(x, y) / divisor * texture.size) & (texture.size - 1);
                const int v = (int)(int64_t)std::floor(t.at(x, y) / divisor * texture.size) & (texture.size - 1);
                const int pixel = v * texture.size + u, texel = texture.texels[texture.places != nullptr ? texture.places[pixel] : pixel];
                if (!texture.opaque && texel == 0) continue;
                for (int i = 0; i < 3; i++) color[i] = std::min((texel >> (16 - 8 * i) & 0xFF) * color[i] >> 7, 255);
            } else if (alpha != 0) {
                for (int i = 0; i < 3; i++) {
                    const int under = row[x] >> (16 - 8 * i) & 0xFF;
                    color[i] = std::min(std::max(((color[i] - under) * source >> 7) + under, 0), 255);
                }
            }
            if (nearest != nullptr && leavesDepth) *nearest = depth;
            row[x] = color[0] << 16 | color[1] << 8 | color[2];
            pixels++;
        }
    }
}

} // namespace rt4
