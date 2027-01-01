#include "world/GroundTile.h"

#include <new>
#include <type_traits>

#include "core/ColorUtils.h"
#include "world/MapMemory.h"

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

void GroundTile::Remover::operator()(GroundTile* tile) const {
    static_assert(std::is_trivially_destructible<GroundTile>::value, "nothing else to do than to give back its place");
    MapMemory::give(tile, sizeOf(tile->shape));
}

GroundTile::Owner GroundTile::create(int shape, int rotation, const Corners& heights, const Corners& underlay, const Corners& overlay, int texture,
                                     int underlayRgb, int overlayRgb, bool flat) {
    Owner tile(new (MapMemory::take(sizeOf(shape))) GroundTile(shape, rotation, flat, texture));
    const auto pack = [](const Corners& from, uint16_t* to) {
        for (int i = 0; i < 4; i++) to[i] = from.at[i] == colors::NO_COLOR ? (uint16_t)NONE : (uint16_t)from.at[i];
    };
    pack(overlay, tile->overlay_);
    if (shape != PLAIN) pack(underlay, reinterpret_cast<uint16_t*>(tile.get() + 1));
    for (int i = 0; i < 4; i++) tile->heights_[i] = (int16_t)heights.at[i];
    for (int i = 0; i < 3; i++) {
        tile->underlayRgb_[i] = (uint8_t)(underlayRgb >> (16 - 8 * i));
        tile->overlayRgb_[i] = (uint8_t)(overlayRgb >> (16 - 8 * i));
    }
    return tile;
}

GroundTile::Mesh GroundTile::mesh(int tileX, int tileY) const {
    static const Corners CORNER_X = {{0, 128, 128, 0}}, CORNER_Y = {{0, 0, 128, 128}};
    const Shape& form = SHAPES[shape];
    const auto unpack = [](const uint16_t* from) {
        Corners to;
        for (int i = 0; i < 4; i++) to.at[i] = from[i] == NONE ? (int)colors::NO_COLOR : from[i];
        return to;
    };
    const Corners heights = {{heights_[0], heights_[1], heights_[2], heights_[3]}};
    const Corners overlay = unpack(overlay_), underlay = shape == PLAIN ? overlay : unpack(reinterpret_cast<const uint16_t*>(this + 1));
    Mesh mesh;
    mesh.vertexCount = 4 + form.extraCount;
    mesh.triangleCount = form.triangleCount;
    int underlayColors[6], overlayColors[6];
    for (int i = 0; i < mesh.vertexCount; i++) {
        if (i < 4) {  // a corner, and most have no other vertices
            mesh.vertices[i] = {(int16_t)(tileX * 128 + CORNER_X.at[i]), (int16_t)(tileY * 128 + CORNER_Y.at[i]), heights_[i]};
            underlayColors[i] = underlay.at[i];
            overlayColors[i] = overlay.at[i];
            continue;
        }
        const int extra = form.extra[i - 4], place = (extra & ~3) | ((extra - rotation) & 3);
        int x = valueAt(CORNER_X, place), y = valueAt(CORNER_Y, place);
        if (place >= INNER_SIDE) {
            x = (x + 64) / 2;
            y = (y + 64) / 2;
        }
        mesh.vertices[i] = {(int16_t)(tileX * 128 + x), (int16_t)(tileY * 128 + y), valueAt(heights, place)};
        underlayColors[i] = valueAt(underlay, place);
        overlayColors[i] = valueAt(overlay, place);
    }
    for (int i = 0; i < form.triangleCount; i++) {
        const auto& from = form.triangles[i];
        Triangle& to = mesh.triangles[i];
        const int vertex[] = {from.a, from.b, from.c};
        for (int j = 0; j < 3; j++) {
            const int v = vertex[j] < 4 ? (vertex[j] - rotation) & 3 : vertex[j];
            to.vertex[j] = (uint8_t)v;
            to.color[j] = from.isOverlay ? overlayColors[v] : underlayColors[v];
        }
        to.texture = from.isOverlay ? texture_ : (int16_t)-1;
    }
    return mesh;
}

} // namespace rt4
