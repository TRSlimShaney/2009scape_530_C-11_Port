#ifndef RT4_LIGHTMESH_H
#define RT4_LIGHTMESH_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GlVertexBufferObject;
class HashTable;
class Light;

class LightMesh : public jvm::JObject {
public:
    jvm::Ref<GlVertexBufferObject> vertexVbo;
    jvm::JArray<int> indices;
    jvm::JArray<int8_t> colorG;
    jvm::JArray<int> vertexX;
    jvm::Ref<GlVertexBufferObject> indexVbo;
    jvm::Ref<jext::java_nio_ByteBuffer> vertexBuffer;
    jvm::JArray<int> vertexZ;
    jvm::JArray<int> vertexY;
    jvm::JArray<int8_t> colorB;
    int indexCapacity{};
    jvm::Ref<jext::java_nio_ByteBuffer> indexBuffer;
    int vertexCount{};
    jvm::JArray<int8_t> colorR;
    int indexCount{};
    jvm::Ref<HashTable> vertexCache;
    int vertexCapacity{};

    LightMesh();
    virtual ~LightMesh();

    int addVertex(jvm::Ref<Light> light, int x, int y, int z, float normalX, float normalY, float normalZ);
    void upload();
    void allocate();
    void draw();
    void addFan(jvm::JArray<int> fan);
};

} // namespace rt4

#endif
