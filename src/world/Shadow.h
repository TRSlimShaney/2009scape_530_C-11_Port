#ifndef RT4_SHADOW_H
#define RT4_SHADOW_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class GlVertexBufferObject;
class SoftwareIndexedSprite;

class Shadow : public Object {
public:
    static Array<int8_t> pixels;
    Ref<GlVertexBufferObject> indexVbo;
    Ref<jext::java_nio_ByteBuffer> indexBuffer;
    Ref<jext::java_nio_ByteBuffer> vertexBuffer;
    Ref<GlVertexBufferObject> vertexVbo;
    bool outputToSprite = true;
    int pixelHash = -1;
    int textureId{};

    Shadow();
    virtual ~Shadow();

    void buildShadowMesh(Array<Array<int>> heightmap, int tileX, int tileY);
    bool updateShadowTexture(Ref<SoftwareIndexedSprite> sprite, int offsetX, int offsetY);
    void renderShadow();
};

} // namespace rt4

#endif
