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

    struct Mesh {
        int vertexCount, triangleCount;
        Vertex vertices[6];  // the first four are the corners
        Triangle triangles[6];
    };

    struct Remover { void operator()(GroundTile* tile) const; };
    typedef std::unique_ptr<GroundTile, Remover> Owner;

    // rotation: in quarters. Of a plain tile only the overlay colors are used.
    static Owner create(int shape, int rotation, const Corners& heights, const Corners& underlay, const Corners& overlay, int texture,
                        int underlayRgb, int overlayRgb, bool flat);

    const uint8_t shape;
    const uint8_t rotation : 7;
    const bool flat : 1;  // one texture goes over all of it, whatever its shape

    int underlayRgb() const { return rgbOf(underlayRgb_); }  // on the minimap; 0 is none
    int overlayRgb() const { return rgbOf(overlayRgb_); }
    bool isEmpty() const { return shape == PLAIN && overlay_[0] == NONE; }
    Mesh mesh(int tileX, int tileY) const;

private:
    // There are more than ten thousand of them, so the vertices and triangles, which follow from the shape and the corners,
    // aren't kept. The colors of the underlay come after it in the same place of MapMemory, but not of a plain tile.
    enum : uint16_t { NONE = 0xFFFF };  // for colors::NO_COLOR. The lightness of a color is never this high.
    const int16_t texture_;
    uint8_t underlayRgb_[3], overlayRgb_[3];
    int16_t heights_[4];
    uint16_t overlay_[4];

    GroundTile(int shape, int rotation, bool flat, int texture) : shape((uint8_t)shape), rotation((uint8_t)rotation), flat(flat), texture_((int16_t)texture) {}
    static int rgbOf(const uint8_t (&rgb)[3]) { return rgb[0] << 16 | rgb[1] << 8 | rgb[2]; }
    static size_t sizeOf(int shape) { return sizeof(GroundTile) + (shape == PLAIN ? 0 : 4 * sizeof(uint16_t)); }
};

} // namespace rt4

#endif
