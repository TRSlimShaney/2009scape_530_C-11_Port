#ifndef RT4_GROUNDTILE_H
#define RT4_GROUNDTILE_H

#include <cstddef>
#include <cstdint>
#include <memory>

namespace rt4 {

// The ground of a tile: triangles of the underlay (grass, earth) and the overlay on it (path, water)
class GroundTile {
public:
    static const int PLAIN = 1;  // the shape with just one of them

    struct Corners { int at[4]; };  // south-west, south-east, north-east, north-west

    struct Vertex {
        int16_t x, y;
        int height;
    };
    struct Triangle {
        int color[3];
        int16_t texture;  // or -1
        uint8_t vertex[3];
    };

    struct Remover { void operator()(GroundTile* tile) const; };
    typedef std::unique_ptr<GroundTile, Remover> Owner;

    // rotation: in quarters. Of a plain tile only the overlay colors are used.
    static Owner create(int shape, int rotation, int tileX, int tileY, const Corners& heights, const Corners& underlay, const Corners& overlay, int texture,
                        int underlayRgb, int overlayRgb, bool flat);

    const uint8_t shape, rotation;
    const bool flat;  // one texture goes over all of it, whatever its shape
    const uint8_t vertexCount, triangleCount;
    const int underlayRgb, overlayRgb;  // on the minimap; 0 is none

    const Vertex* vertices() const { return reinterpret_cast<const Vertex*>(this + 1); }  // the first four are the corners
    const Triangle* triangles() const { return reinterpret_cast<const Triangle*>(vertices() + vertexCount); }

private:
    GroundTile(int shape, int rotation, bool flat, int vertexCount, int triangleCount, int underlayRgb, int overlayRgb)
        : shape((uint8_t)shape), rotation((uint8_t)rotation), flat(flat), vertexCount((uint8_t)vertexCount), triangleCount((uint8_t)triangleCount),
          underlayRgb(underlayRgb), overlayRgb(overlayRgb) {}
    // There are thousands of them, most with the fewest vertices and triangles: they follow it in the same place of MapMemory.
    static size_t sizeWith(int vertexCount, int triangleCount) { return sizeof(GroundTile) + vertexCount * sizeof(Vertex) + triangleCount * sizeof(Triangle); }
};

} // namespace rt4

#endif
