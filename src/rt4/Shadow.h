#ifndef RT4_SHADOW_H
#define RT4_SHADOW_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GlVertexBufferObject;
class SoftwareIndexedSprite;

class Shadow : public jvm::JObject {
public:
    static jvm::JArray<int8_t> pixels;
    jvm::Ref<GlVertexBufferObject> indexVbo;
    jvm::Ref<jext::java_nio_ByteBuffer> indexBuffer;
    jvm::Ref<jext::java_nio_ByteBuffer> vertexBuffer;
    jvm::Ref<GlVertexBufferObject> vertexVbo;
    bool outputToSprite = true;
    int pixelHash = -1;
    int textureId{};

    Shadow();
    virtual ~Shadow();

    void buildShadowMesh(jvm::JArray<jvm::JArray<int> > heightmap, int tileX, int tileY);
    bool updateShadowTexture(jvm::Ref<SoftwareIndexedSprite> sprite, int offsetX, int offsetY);
    void renderShadow();

    static void clinit();
};

} // namespace rt4

#endif
