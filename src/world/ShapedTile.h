#ifndef RT4_SHAPEDTILE_H
#define RT4_SHAPEDTILE_H

#include "jvm/jvm.h"

namespace rt4 {

class ShapedTile : public Object {
public:
    static Array<Array<int>> VERTEX_INDICES;
    static Array<Array<int>> TRIANGLE_INDICES;
    bool flat = true;
    int shape{};
    int rotation{};
    int textureId{};
    int flatColor{};
    Array<int> vertexX;
    Array<int> vertexY;
    Array<int> vertexZ;
    Array<int> triangleVertexA;
    Array<int> triangleVertexB;
    Array<int> triangleVertexC;
    Array<int> triangleColorA;
    Array<int> triangleColorB;
    Array<int> triangleColorC;
    Array<int> triangleTextureId;

    ShapedTile(int shape, int rotation, int overlayTexture, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW, int colorSW, int colorSE, int colorNE, int colorNW, int overlayColorSW, int overlayColorSE, int overlayColorNE, int overlayColorNW, int textureId, int flatColor);
};

} // namespace rt4

#endif
