#ifndef RT4_LIGHTMESH_H
#define RT4_LIGHTMESH_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class IntNode;
class GlVertexBufferObject;
template <typename T> class HashTable;
class Light;

class LightMesh : public jvm::JObject {
public:
    Ref<GlVertexBufferObject> vertexVbo;
    JArray<int> indices;
    JArray<int8_t> colorG;
    JArray<int> vertexX;
    Ref<GlVertexBufferObject> indexVbo;
    Ref<jext::java_nio_ByteBuffer> vertexBuffer;
    JArray<int> vertexZ;
    JArray<int> vertexY;
    JArray<int8_t> colorB;
    int indexCapacity{};
    Ref<jext::java_nio_ByteBuffer> indexBuffer;
    int vertexCount{};
    JArray<int8_t> colorR;
    int indexCount{};
    Ref<HashTable<IntNode>> vertexCache;
    int vertexCapacity{};

    LightMesh();
    virtual ~LightMesh();

    int addVertex(Ref<Light> light, int x, int y, int z, float normalX, float normalY, float normalZ);
    void upload();
    void allocate();
    void draw();
    void addFan(JArray<int> fan);
};

} // namespace rt4

#endif
