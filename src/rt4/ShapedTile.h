#ifndef RT4_SHAPEDTILE_H
#define RT4_SHAPEDTILE_H

#include "jvm/jvm.h"

namespace rt4 {

class ShapedTile : public jvm::JObject {
public:
    static jvm::JArray<jvm::JArray<int> > VERTEX_INDICES;
    static jvm::JArray<jvm::JArray<int> > TRIANGLE_INDICES;
    bool flat = true;
    int shape{};
    int rotation{};
    int textureId{};
    int flatColor{};
    jvm::JArray<int> vertexX;
    jvm::JArray<int> vertexY;
    jvm::JArray<int> vertexZ;
    jvm::JArray<int> triangleVertexA;
    jvm::JArray<int> triangleVertexB;
    jvm::JArray<int> triangleVertexC;
    jvm::JArray<int> triangleColorA;
    jvm::JArray<int> triangleColorB;
    jvm::JArray<int> triangleColorC;
    jvm::JArray<int> triangleTextureId;

    ShapedTile(int shape, int rotation, int overlayTexture, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW, int colorSW, int colorSE, int colorNE, int colorNW, int overlayColorSW, int overlayColorSE, int overlayColorNE, int overlayColorNW, int textureId, int flatColor);
    virtual ~ShapedTile();

    static void clinit();
};

} // namespace rt4

#endif
