#ifndef RT4_SHADOW_H
#define RT4_SHADOW_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GlVertexBufferObject;
class SoftwareIndexedSprite;

class Shadow : public jvm::JObject {
public:
    static JArray<int8_t> pixels;
    Ref<GlVertexBufferObject> indexVbo;
    Ref<jext::java_nio_ByteBuffer> indexBuffer;
    Ref<jext::java_nio_ByteBuffer> vertexBuffer;
    Ref<GlVertexBufferObject> vertexVbo;
    bool outputToSprite = true;
    int pixelHash = -1;
    int textureId{};

    Shadow();
    virtual ~Shadow();

    void buildShadowMesh(JArray<JArray<int>> heightmap, int tileX, int tileY);
    bool updateShadowTexture(Ref<SoftwareIndexedSprite> sprite, int offsetX, int offsetY);
    void renderShadow();

    static void clinit();
};

} // namespace rt4

#endif
