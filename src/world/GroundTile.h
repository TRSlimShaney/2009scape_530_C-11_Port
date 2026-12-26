#ifndef RT4_GROUNDTILE_H
#define RT4_GROUNDTILE_H

#include <cstdint>

#include "core/Object.h"

namespace rt4 {

// The ground of a tile: triangles of the underlay (grass, earth) and the overlay on it (path, water)
class GroundTile : public Object {
public:
    static const int PLAIN = 1;  // the shape with just one of them

    struct Corners { int at[4]; };  // south-west, south-east, north-east, north-west

    struct Vertex { int x, y, height; };
    struct Triangle {
        uint8_t vertex[3];
        int color[3];
        int texture;  // or -1
    };

    // rotation: in quarters. Of a plain tile only the overlay colors are used.
    GroundTile(int shape, int rotation, int tileX, int tileY, const Corners& heights, const Corners& underlay, const Corners& overlay, int texture,
               int underlayRgb, int overlayRgb, bool flat);

    int shape, rotation;
    int underlayRgb, overlayRgb;  // on the minimap; 0 is none
    bool flat;                    // one texture goes over all of it, whatever its shape

    int vertexCount, triangleCount;
    Vertex vertices[6];  // the first four are the corners
    Triangle triangles[6];
};

} // namespace rt4

#endif
