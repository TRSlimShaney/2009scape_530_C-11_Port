#ifndef RT4_LIGHTMESH_H
#define RT4_LIGHTMESH_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class IntNode;
class GlVertexBufferObject;
template <typename T> class HashTable;
class Light;

class LightMesh : public Object {
public:
    Ref<GlVertexBufferObject> vertexVbo;
    Array<int> indices;
    Array<int8_t> colorG;
    Array<int> vertexX;
    Ref<GlVertexBufferObject> indexVbo;
    Ref<jext::java_nio_ByteBuffer> vertexBuffer;
    Array<int> vertexZ;
    Array<int> vertexY;
    Array<int8_t> colorB;
    int indexCapacity{};
    Ref<jext::java_nio_ByteBuffer> indexBuffer;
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
