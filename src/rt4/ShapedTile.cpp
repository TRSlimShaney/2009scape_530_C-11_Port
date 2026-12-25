#include "rt4/ShapedTile.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<int> > ShapedTile::VERTEX_INDICES;
jvm::JArray<jvm::JArray<int> > ShapedTile::TRIANGLE_INDICES;

ShapedTile::ShapedTile(int shape, int rotation, int overlayTexture, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW, int colorSW, int colorSE, int colorNE, int colorNW, int overlayColorSW, int overlayColorSE, int overlayColorNE, int overlayColorNW, int textureId, int flatColor) {
    if ((heightSW != heightSE) || (heightSW != heightNE) || (heightSW != heightNW)) {
        flat = false;
    }
    this->shape = shape;
    this->rotation = rotation;
    this->textureId = textureId;
    this->flatColor = flatColor;
    int16_t tileSize = (int16_t)128;
    int halfTile = tileSize / 2;
    int quarterTile = tileSize / 4;
    int threeQuarterTile = tileSize * 3 / 4;
    jvm::JArray<int> vertexIndexDef = VERTEX_INDICES[shape];
    int vertexCount = vertexIndexDef.length();
    vertexX = jvm::JArray<int>(vertexCount);
    vertexY = jvm::JArray<int>(vertexCount);
    vertexZ = jvm::JArray<int>(vertexCount);
    jvm::JArray<int> underlayVertexColors = jvm::JArray<int>(vertexCount);
    jvm::JArray<int> overlayVertexColors = jvm::JArray<int>(vertexCount);
    int baseFineX = tileX * tileSize;
    int baseFineZ = tileY * tileSize;
    int vertexCode = 0;
    int vx = 0;
    int vz = 0;
    int vy = 0;
    int vColor = 0;
    int vOverlayColor = 0;
    for (int v = 0; v < vertexCount; v++) {
        vertexCode = vertexIndexDef[v];
        if ((vertexCode & 0x1) == 0 && vertexCode <= 8) {
            vertexCode = ((vertexCode - rotation - rotation - 1) & 0x7) + 1;
        }
        if (vertexCode > 8 && vertexCode <= 12) {
            vertexCode = ((vertexCode - rotation - 9) & 0x3) + 9;
        }
        if (vertexCode > 12 && vertexCode <= 16) {
            vertexCode = ((vertexCode - rotation - 13) & 0x3) + 13;
        }
        if (vertexCode == 1) {
            vx = baseFineX;
            vz = baseFineZ;
            vy = heightSW;
            vColor = colorSW;
            vOverlayColor = overlayColorSW;
        } else if (vertexCode == 2) {
            vx = baseFineX + halfTile;
            vz = baseFineZ;
            vy = (heightSW + heightSE) >> 1;
            vColor = (colorSW + colorSE) >> 1;
            vOverlayColor = (overlayColorSW + overlayColorSE) >> 1;
        } else if (vertexCode == 3) {
            vx = baseFineX + tileSize;
            vz = baseFineZ;
            vy = heightSE;
            vColor = colorSE;
            vOverlayColor = overlayColorSE;
        } else if (vertexCode == 4) {
            vx = baseFineX + tileSize;
            vz = baseFineZ + halfTile;
            vy = (heightSE + heightNE) >> 1;
            vColor = (colorSE + colorNE) >> 1;
            vOverlayColor = (overlayColorSE + overlayColorNE) >> 1;
        } else if (vertexCode == 5) {
            vx = baseFineX + tileSize;
            vz = baseFineZ + tileSize;
            vy = heightNE;
            vColor = colorNE;
            vOverlayColor = overlayColorNE;
        } else if (vertexCode == 6) {
            vx = baseFineX + halfTile;
            vz = baseFineZ + tileSize;
            vy = (heightNE + heightNW) >> 1;
            vColor = (colorNE + colorNW) >> 1;
            vOverlayColor = (overlayColorNE + overlayColorNW) >> 1;
        } else if (vertexCode == 7) {
            vx = baseFineX;
            vz = baseFineZ + tileSize;
            vy = heightNW;
            vColor = colorNW;
            vOverlayColor = overlayColorNW;
        } else if (vertexCode == 8) {
            vx = baseFineX;
            vz = baseFineZ + halfTile;
            vy = (heightNW + heightSW) >> 1;
            vColor = (colorNW + colorSW) >> 1;
            vOverlayColor = (overlayColorNW + overlayColorSW) >> 1;
        } else if (vertexCode == 9) {
            vx = baseFineX + halfTile;
            vz = baseFineZ + quarterTile;
            vy = (heightSW + heightSE) >> 1;
            vColor = (colorSW + colorSE) >> 1;
            vOverlayColor = (overlayColorSW + overlayColorSE) >> 1;
        } else if (vertexCode == 10) {
            vx = baseFineX + threeQuarterTile;
            vz = baseFineZ + halfTile;
            vy = (heightSE + heightNE) >> 1;
            vColor = (colorSE + colorNE) >> 1;
            vOverlayColor = (overlayColorSE + overlayColorNE) >> 1;
        } else if (vertexCode == 11) {
            vx = baseFineX + halfTile;
            vz = baseFineZ + threeQuarterTile;
            vy = (heightNE + heightNW) >> 1;
            vColor = (colorNE + colorNW) >> 1;
            vOverlayColor = (overlayColorNE + overlayColorNW) >> 1;
        } else if (vertexCode == 12) {
            vx = baseFineX + quarterTile;
            vz = baseFineZ + halfTile;
            vy = (heightNW + heightSW) >> 1;
            vColor = (colorNW + colorSW) >> 1;
            vOverlayColor = (overlayColorNW + overlayColorSW) >> 1;
        } else if (vertexCode == 13) {
            vx = baseFineX + quarterTile;
            vz = baseFineZ + quarterTile;
            vy = heightSW;
            vColor = colorSW;
            vOverlayColor = overlayColorSW;
        } else if (vertexCode == 14) {
            vx = baseFineX + threeQuarterTile;
            vz = baseFineZ + quarterTile;
            vy = heightSE;
            vColor = colorSE;
            vOverlayColor = overlayColorSE;
        } else if (vertexCode == 15) {
            vx = baseFineX + threeQuarterTile;
            vz = baseFineZ + threeQuarterTile;
            vy = heightNE;
            vColor = colorNE;
            vOverlayColor = overlayColorNE;
        } else {
            vx = baseFineX + quarterTile;
            vz = baseFineZ + threeQuarterTile;
            vy = heightNW;
            vColor = colorNW;
            vOverlayColor = overlayColorNW;
        }
        vertexX[v] = vx;
        vertexY[v] = vy;
        vertexZ[v] = vz;
        underlayVertexColors[v] = vColor;
        overlayVertexColors[v] = vOverlayColor;
    }
    jvm::JArray<int> triangleIndexDef = TRIANGLE_INDICES[shape];
    vertexCode = triangleIndexDef.length() / 4;
    triangleVertexA = jvm::JArray<int>(vertexCode);
    triangleVertexB = jvm::JArray<int>(vertexCode);
    triangleVertexC = jvm::JArray<int>(vertexCode);
    triangleColorA = jvm::JArray<int>(vertexCode);
    triangleColorB = jvm::JArray<int>(vertexCode);
    triangleColorC = jvm::JArray<int>(vertexCode);
    if (overlayTexture != -1) {
        triangleTextureId = jvm::JArray<int>(vertexCode);
    }
    vx = 0;
    for (vz = 0; vz < vertexCode; vz++) {
        vy = triangleIndexDef[vx];
        vColor = triangleIndexDef[vx + 1];
        vOverlayColor = triangleIndexDef[vx + 2];
        int vertC = triangleIndexDef[vx + 3];
        vx += 4;
        if (vColor < 4) {
            vColor = (vColor - rotation) & 0x3;
        }
        if (vOverlayColor < 4) {
            vOverlayColor = (vOverlayColor - rotation) & 0x3;
        }
        if (vertC < 4) {
            vertC = (vertC - rotation) & 0x3;
        }
        triangleVertexA[vz] = vColor;
        triangleVertexB[vz] = vOverlayColor;
        triangleVertexC[vz] = vertC;
        if (vy == 0) {
            triangleColorA[vz] = underlayVertexColors[vColor];
            triangleColorB[vz] = underlayVertexColors[vOverlayColor];
            triangleColorC[vz] = underlayVertexColors[vertC];
            if (triangleTextureId != nullptr) {
                triangleTextureId[vz] = -1;
            }
        } else {
            triangleColorA[vz] = overlayVertexColors[vColor];
            triangleColorB[vz] = overlayVertexColors[vOverlayColor];
            triangleColorC[vz] = overlayVertexColors[vertC];
            if (triangleTextureId != nullptr) {
                triangleTextureId[vz] = overlayTexture;
            }
        }
    }
    vz = heightSW;
    vy = heightSE;
    if (heightSE < heightSW) {
        vz = heightSE;
    }
    if (heightSE > heightSE) {
        vy = heightSE;
    }
    if (heightNE < vz) {
        vz = heightNE;
    }
    if (heightNE > heightSE) {
        vy = heightNE;
    }
    if (heightNW < vz) {
    }
    if (heightNW > vy) {
    }
}

ShapedTile::~ShapedTile() {
}

// static initializers, in Java's textual order
void ShapedTile::clinit() {
    VERTEX_INDICES = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>{1, 3, 5, 7}, jvm::JArray<int>{1, 3, 5, 7}, jvm::JArray<int>{1, 3, 5, 7}, jvm::JArray<int>{1, 3, 5, 7, 6},
        jvm::JArray<int>{1, 3, 5, 7, 6}, jvm::JArray<int>{1, 3, 5, 7, 6}, jvm::JArray<int>{1, 3, 5, 7, 6},
        jvm::JArray<int>{1, 3, 5, 7, 2, 6}, jvm::JArray<int>{1, 3, 5, 7, 2, 8}, jvm::JArray<int>{1, 3, 5, 7, 2, 8},
        jvm::JArray<int>{1, 3, 5, 7, 11, 12}, jvm::JArray<int>{1, 3, 5, 7, 11, 12}, jvm::JArray<int>{1, 3, 5, 7, 13, 14}};
    TRIANGLE_INDICES = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>{0, 1, 2, 3, 0, 0, 1, 3}, jvm::JArray<int>{1, 1, 2, 3, 1, 0, 1, 3}, jvm::JArray<int>{0, 1, 2, 3, 1, 0, 1, 3},
        jvm::JArray<int>{0, 0, 1, 2, 0, 0, 2, 4, 1, 0, 4, 3}, jvm::JArray<int>{0, 0, 1, 4, 0, 0, 4, 3, 1, 1, 2, 4},
        jvm::JArray<int>{0, 0, 4, 3, 1, 0, 1, 2, 1, 0, 2, 4}, jvm::JArray<int>{0, 1, 2, 4, 1, 0, 1, 4, 1, 0, 4, 3},
        jvm::JArray<int>{0, 4, 1, 2, 0, 4, 2, 5, 1, 0, 4, 5, 1, 0, 5, 3}, jvm::JArray<int>{0, 4, 1, 2, 0, 4, 2, 3, 0, 4, 3, 5, 1, 0, 4, 5},
        jvm::JArray<int>{0, 0, 4, 5, 1, 4, 1, 2, 1, 4, 2, 3, 1, 4, 3, 5}, jvm::JArray<int>{0, 0, 1, 5, 0, 1, 4, 5, 0, 1, 2, 4, 1, 0, 5, 3, 1, 5, 4, 3, 1, 4, 2, 3},
        jvm::JArray<int>{1, 0, 1, 5, 1, 1, 4, 5, 1, 1, 2, 4, 0, 0, 5, 3, 0, 5, 4, 3, 0, 4, 2, 3}, jvm::JArray<int>{1, 0, 5, 4, 1, 0, 1, 5, 0, 0, 4, 3, 0, 4, 5, 3, 0, 5, 2, 3, 0, 1, 2, 5}};
}

} // namespace rt4
