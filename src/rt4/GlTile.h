#ifndef RT4_GLTILE_H
#define RT4_GLTILE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/Node.h"

namespace rt4 {

class Buffer;
class GlVertexBufferObject;
class HashTable;
class Tile;

class GlTile : public Node {
public:
    static jvm::Ref<jext::java_nio_ByteBuffer> blendByteBuffer;
    static jvm::Ref<Buffer> opaqueIndexBuffer;
    static jvm::Ref<Buffer> blendIndexBuffer;
    static jvm::Ref<jext::java_nio_ByteBuffer> opaqueByteBuffer;
    jvm::Ref<jext::java_nio_ByteBuffer> vertexByteBuffer;
    jvm::JArray<float> vertexUnderwaterCoord;
    jvm::JArray<int> vertexColor;
    jvm::JArray<int> faceTileY;
    jvm::JArray<int> faceTileX;
    jvm::JArray<int> vertexZ;
    jvm::Ref<HashTable> vertexDedup;
    jvm::JArray<float> vertexNormalZ;
    jvm::JArray<jvm::JArray<int> > faceVertexIndices;
    jvm::JArray<int> vertexY;
    jvm::JArray<jvm::JArray<int> > faceBlendIndices;
    jvm::Ref<GlVertexBufferObject> vertexVbo;
    jvm::JArray<float> vertexNormalY;
    jvm::JArray<int> facePlane;
    jvm::JArray<float> vertexNormalX;
    jvm::JArray<bool> faceBlend;
    jvm::JArray<int> vertexX;
    int vertexCapacity = 0;
    int blendIndexCount = 0;
    int opaqueIndexCount = 0;
    int vertexCount = 0;
    int faceCapacity = 0;
    int faceCount = 0;
    int texture{};
    float textureScale{};
    bool blend{};
    bool underwater{};
    int underwaterColor{};

    GlTile(int texture, float textureScale, bool blend, bool underwater, int underwaterColor);
    virtual ~GlTile();

    static void resetStaticBuffers();
    void allocateBuffers();
    int addVertex(int x, int y, int z, float normalX, float normalY, float normalZ, int color, float underwaterCoord);
    void uploadVertexData();
    void renderTiles(jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, float depthLayer, bool depthOnly);
    int addFace(int plane, int tileX, int tileY, jvm::JArray<int> vertexIndices, jvm::JArray<int> blendIndices, bool isBlend);
};

} // namespace rt4

#endif
