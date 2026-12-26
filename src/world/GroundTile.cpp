#include "world/GroundTile.h"

namespace rt4 {

namespace {

// Places on a tile, four of each: corners, the middle of the sides, and both of these halfway to the
// middle of the tile
enum { CORNER = 0, SIDE = 4, INNER_SIDE = 8, INNER_CORNER = 12 };

struct Shape {
    int extraCount;
    int extra[2];  // places of the vertices besides the corners
    int triangleCount;
    struct { int isOverlay, a, b, c; } triangles[6];
};

const Shape SHAPES[] = {
    {0, {}, 2, {{0, 1, 2, 3}, {0, 0, 1, 3}}},
    {0, {}, 2, {{1, 2, 3, 1}, {1, 0, 1, 3}}},
    {0, {}, 2, {{0, 1, 2, 3}, {1, 0, 1, 3}}},
    {1, {SIDE + 2}, 3, {{0, 0, 1, 2}, {0, 0, 2, 4}, {1, 0, 4, 3}}},
    {1, {SIDE + 2}, 3, {{0, 0, 1, 4}, {0, 0, 4, 3}, {1, 1, 2, 4}}},
    {1, {SIDE + 2}, 3, {{0, 0, 4, 3}, {1, 0, 1, 2}, {1, 0, 2, 4}}},
    {1, {SIDE + 2}, 3, {{0, 1, 2, 4}, {1, 0, 1, 4}, {1, 0, 4, 3}}},
    {2, {SIDE, SIDE + 2}, 4, {{0, 4, 1, 2}, {0, 4, 2, 5}, {1, 0, 4, 5}, {1, 0, 5, 3}}},
    {2, {SIDE, SIDE + 3}, 4, {{0, 4, 1, 2}, {0, 4, 2, 3}, {0, 4, 3, 5}, {1, 0, 4, 5}}},
    {2, {SIDE, SIDE + 3}, 4, {{0, 0, 4, 5}, {1, 4, 1, 2}, {1, 4, 2, 3}, {1, 4, 3, 5}}},
    {2, {INNER_SIDE + 2, INNER_SIDE + 3}, 6, {{0, 0, 1, 5}, {0, 1, 4, 5}, {0, 1, 2, 4}, {1, 0, 5, 3}, {1, 5, 4, 3}, {1, 4, 2, 3}}},
    {2, {INNER_SIDE + 2, INNER_SIDE + 3}, 6, {{1, 0, 1, 5}, {1, 1, 4, 5}, {1, 1, 2, 4}, {0, 0, 5, 3}, {0, 5, 4, 3}, {0, 4, 2, 3}}},
    {2, {INNER_CORNER, INNER_CORNER + 1}, 6, {{1, 0, 5, 4}, {1, 0, 1, 5}, {0, 0, 4, 3}, {0, 4, 5, 3}, {0, 5, 2, 3}, {0, 1, 2, 5}}},
};

// Of a corner, or halfway between it and the next one
int valueAt(const GroundTile::Corners& corners, int place) {
    const int i = place & 3;
    const bool isCorner = (place & ~3) == CORNER || (place & ~3) == INNER_CORNER;
    return isCorner ? corners.at[i] : (corners.at[i] + corners.at[(i + 1) & 3]) >> 1;
}

} // namespace

GroundTile::GroundTile(int shape, int rotation, int tileX, int tileY, const Corners& heights, const Corners& underlay, const Corners& overlay, int texture,
                       int underlayRgb, int overlayRgb, bool flat)
    : shape(shape), rotation(rotation), underlayRgb(underlayRgb), overlayRgb(overlayRgb), flat(flat) {
    static const Corners CORNER_X = {{0, 128, 128, 0}}, CORNER_Y = {{0, 0, 128, 128}};
    const Shape& form = SHAPES[shape];
    vertexCount = 4 + form.extraCount;
    int underlayColors[6], overlayColors[6];
    for (int i = 0; i < vertexCount; i++) {
        int place = i;
        if (i >= 4) {
            const int extra = form.extra[i - 4];
            place = (extra & ~3) | ((extra - rotation) & 3);
        }
        int x = valueAt(CORNER_X, place), y = valueAt(CORNER_Y, place);
        if (place >= INNER_SIDE) {
            x = (x + 64) / 2;
            y = (y + 64) / 2;
        }
        vertices[i] = {tileX * 128 + x, tileY * 128 + y, valueAt(heights, place)};
        underlayColors[i] = valueAt(underlay, place);
        overlayColors[i] = valueAt(overlay, place);
    }
    triangleCount = form.triangleCount;
    for (int i = 0; i < triangleCount; i++) {
        const auto& from = form.triangles[i];
        Triangle& to = triangles[i];
        const int vertex[] = {from.a, from.b, from.c};
        for (int j = 0; j < 3; j++) {
            const int v = vertex[j] < 4 ? (vertex[j] - rotation) & 3 : vertex[j];
            to.vertex[j] = (uint8_t)v;
            to.color[j] = from.isOverlay ? overlayColors[v] : underlayColors[v];
        }
        to.texture = from.isOverlay ? texture : -1;
    }
}

} // namespace rt4
