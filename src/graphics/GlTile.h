#ifndef RT4_GLTILE_H
#define RT4_GLTILE_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "core/Node.h"

namespace rt4 {

class IntNode;
class Buffer;
class GlVertexBufferObject;
template <typename T> class HashTable;
class Tile;

class GlTile : public Node {
public:
    static Ref<jext::java_nio_ByteBuffer> blendByteBuffer;
    static Ref<Buffer> opaqueIndexBuffer;
    static Ref<Buffer> blendIndexBuffer;
    static Ref<jext::java_nio_ByteBuffer> opaqueByteBuffer;
    Ref<jext::java_nio_ByteBuffer> vertexByteBuffer;
    Array<float> vertexUnderwaterCoord;
    Array<int> vertexColor;
    Array<int> faceTileY;
    Array<int> faceTileX;
    Array<int> vertexZ;
    Ref<HashTable<IntNode>> vertexDedup;
    Array<float> vertexNormalZ;
    Array<Array<int>> faceVertexIndices;
    Array<int> vertexY;
    Array<Array<int>> faceBlendIndices;
    Ref<GlVertexBufferObject> vertexVbo;
    Array<float> vertexNormalY;
    Array<int> facePlane;
    Array<float> vertexNormalX;
    Array<bool> faceBlend;
    Array<int> vertexX;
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
    void renderTiles(Array<Array<Array<Ref<Tile>>>> tiles, float depthLayer, bool depthOnly);
    int addFace(int plane, int tileX, int tileY, Array<int> vertexIndices, Array<int> blendIndices, bool isBlend);
};

} // namespace rt4

#endif
