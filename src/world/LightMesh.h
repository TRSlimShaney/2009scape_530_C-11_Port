#ifndef RT4_LIGHTMESH_H
#define RT4_LIGHTMESH_H

#include "jvm/jvm.h"

namespace rt4 {

class IntNode;
class GlBuffer;
template <typename T> class HashTable;
class Light;

class LightMesh : public Object {
public:
    Array<int> indices;
    Array<int8_t> colorG;
    Array<int> vertexX;
    Ref<GlBuffer> vertexBuffer;
    Array<int> vertexZ;
    Array<int> vertexY;
    Array<int8_t> colorB;
    int indexCapacity{};
    Ref<GlBuffer> indexBuffer;
    int vertexCount{};
    Array<int8_t> colorR;
    int indexCount{};
    Ref<HashTable<IntNode>> vertexCache;
    int vertexCapacity{};

    LightMesh();
    virtual ~LightMesh();

    int addVertex(Ref<Light> light, int x, int y, int z, float normalX, float normalY, float normalZ);
    void upload();
    void allocate();
    void draw();
    void addFan(Array<int> fan);
};

} // namespace rt4

#endif
