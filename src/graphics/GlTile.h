#ifndef RT4_GLTILE_H
#define RT4_GLTILE_H

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class GlBuffer;

// The ground of one level that has the same texture, as one mesh for OpenGL
class GlTile {
public:
    const int texture;  // or -1
    const float textureScale;
    const bool blend;  // some of it is drawn over the rest, see-through at its vertices without alpha
    const bool underwater;
    const int underwaterColor;

    GlTile(int texture, float textureScale, bool blend, bool underwater, int underwaterColor);
    ~GlTile();

    // color: 0xRRGGBBAA; depth: under water, as part of that at which nothing can be seen. Gives its index,
    // which is that of one already there if they meet at a side of a tile.
    int addVertex(int x, int y, int z, float normalX, float normalY, float normalZ, int color, float depth);
    // A polygon, drawn if the scene's tile there is visible. see-through: over the others. overlay: more
    // triangles to draw over it, or null.
    void addFace(int level, int tileX, int tileY, ArrayView<const int> polygon, ArrayView<const int> overlay, bool seeThrough);
    bool isEmpty() const { return vertices_.empty(); }
    void upload(Client& client);  // after the last one

    void renderTiles(Client& client, float depthLayer, bool depthOnly);  // those SceneRenderer has yet to draw

private:
    struct Vertex {
        float x, y, z;
        uint8_t color[4];
        float normalX, normalY, normalZ;
        float u, v;
        float depth;  // only sent if underwater
    };
    struct Face {
        int tile;  // SceneRenderer::indexOf
        int triangleEnd, overlayEnd;  // where those of the next begin
        bool seeThrough;
    };

    std::vector<Vertex> vertices_;
    std::unordered_map<int64_t, int> shared_;
    std::vector<Face> faces_;
    std::vector<int> triangles_, overlays_;  // of the faces, one after the other: three vertices each
    Owned<GlBuffer> buffer_;
};

} // namespace rt4

#endif
