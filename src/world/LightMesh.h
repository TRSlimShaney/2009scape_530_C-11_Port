#ifndef RT4_LIGHTMESH_H
#define RT4_LIGHTMESH_H

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Client;
class GlBuffer;
struct Light;

// The light that a lamp throws on the ground, drawn over it
class LightMesh {
public:
    LightMesh();
    ~LightMesh();

    // Gives its index, which is that of one already there if they meet at a side of a tile.
    int addVertex(const Light& light, int x, int y, int z, float normalX, float normalY, float normalZ);
    void addFan(const std::vector<int>& polygon);
    bool isEmpty() const { return indices_.empty(); }
    void upload(Client& client);  // after the last one
    void draw(Client& client);

private:
    struct Vertex {
        uint8_t color[4];
        float x, y, z;
    };

    std::vector<Vertex> vertices_;
    std::vector<int> indices_;
    std::unordered_map<int, int> shared_;
    int indexCount_ = 0;
    Owned<GlBuffer> vertexBuffer_, indexBuffer_;
};

} // namespace rt4

#endif
