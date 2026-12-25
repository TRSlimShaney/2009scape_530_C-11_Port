#ifndef RT4_SHAPEDTILE_H
#define RT4_SHAPEDTILE_H

#include "jvm/jvm.h"

namespace rt4 {

class ShapedTile : public jvm::JObject {
public:
    static JArray<JArray<int>> VERTEX_INDICES;
    static JArray<JArray<int>> TRIANGLE_INDICES;
    bool flat = true;
    int shape{};
    int rotation{};
    int textureId{};
    int flatColor{};
    JArray<int> vertexX;
    JArray<int> vertexY;
    JArray<int> vertexZ;
    JArray<int> triangleVertexA;
    JArray<int> triangleVertexB;
    JArray<int> triangleVertexC;
    JArray<int> triangleColorA;
    JArray<int> triangleColorB;
    JArray<int> triangleColorC;
    JArray<int> triangleTextureId;

    ShapedTile(int shape, int rotation, int overlayTexture, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW, int colorSW, int colorSE, int colorNE, int colorNW, int overlayColorSW, int overlayColorSE, int overlayColorNE, int overlayColorNW, int textureId, int flatColor);
    virtual ~ShapedTile();

    static void clinit();
};

} // namespace rt4

#endif
