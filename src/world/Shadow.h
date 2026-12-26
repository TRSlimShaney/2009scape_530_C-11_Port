#ifndef RT4_SHADOW_H
#define RT4_SHADOW_H

#include "jvm/jvm.h"

namespace rt4 {

class GlBuffer;
class SoftwareIndexedSprite;

class Shadow : public Object {
public:
    static Array<int8_t> pixels;
    Ref<GlBuffer> indexBuffer;
    Ref<GlBuffer> vertexBuffer;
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
