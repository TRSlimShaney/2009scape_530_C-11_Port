// rt4/ShapedTile.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ShapedTile.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ShapedTile ------------------------------------------------------------

jvm::JArray<jvm::JArray<jint> > ShapedTile::VERTEX_INDICES;
jvm::JArray<jvm::JArray<jint> > ShapedTile::TRIANGLE_INDICES;

// client!fg.<init> (IIIIIIIIIIIIIIIIIII)V
ShapedTile::ShapedTile(jint shape, jint rotation, jint overlayTexture, jint tileX, jint tileY, jint heightSW, jint heightSE, jint heightNE, jint heightNW, jint colorSW, jint colorSE, jint colorNE, jint colorNW, jint overlayColorSW, jint overlayColorSE, jint overlayColorNE, jint overlayColorNW, jint textureId, jint flatColor) {
    if ((heightSW != heightSE) || (heightSW != heightNE) || (heightSW != heightNW)) {
        this->flat = false;
    }
    this->shape = shape;
    this->rotation = rotation;
    this->textureId = textureId;
    this->flatColor = flatColor;
    jshort tileSize = (jshort)128;
    jint halfTile = tileSize / 2;
    jint quarterTile = tileSize / 4;
    jint threeQuarterTile = tileSize * 3 / 4;
    jvm::JArray<jint> vertexIndexDef = ShapedTile::VERTEX_INDICES[shape];
    jint vertexCount = vertexIndexDef.length();
    this->vertexX = jvm::JArray<jint>(vertexCount);
    this->vertexY = jvm::JArray<jint>(vertexCount);
    this->vertexZ = jvm::JArray<jint>(vertexCount);
    jvm::JArray<jint> underlayVertexColors = jvm::JArray<jint>(vertexCount);
    jvm::JArray<jint> overlayVertexColors = jvm::JArray<jint>(vertexCount);
    jint baseFineX = tileX * tileSize;
    jint baseFineZ = tileY * tileSize;
    jint vertexCode = 0;
    jint vx = 0;
    jint vz = 0;
    jint vy = 0;
    jint vColor = 0;
    jint vOverlayColor = 0;
    for (jint v = 0; v < vertexCount; v++) {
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
        this->vertexX[v] = vx;
        this->vertexY[v] = vy;
        this->vertexZ[v] = vz;
        underlayVertexColors[v] = vColor;
        overlayVertexColors[v] = vOverlayColor;
    }
    jvm::JArray<jint> triangleIndexDef = ShapedTile::TRIANGLE_INDICES[shape];
    vertexCode = triangleIndexDef.length() / 4;
    this->triangleVertexA = jvm::JArray<jint>(vertexCode);
    this->triangleVertexB = jvm::JArray<jint>(vertexCode);
    this->triangleVertexC = jvm::JArray<jint>(vertexCode);
    this->triangleColorA = jvm::JArray<jint>(vertexCode);
    this->triangleColorB = jvm::JArray<jint>(vertexCode);
    this->triangleColorC = jvm::JArray<jint>(vertexCode);
    if (overlayTexture != -1) {
        this->triangleTextureId = jvm::JArray<jint>(vertexCode);
    }
    vx = 0;
    for (vz = 0; vz < vertexCode; vz++) {
        vy = triangleIndexDef[vx];
        vColor = triangleIndexDef[vx + 1];
        vOverlayColor = triangleIndexDef[vx + 2];
        jint vertC = triangleIndexDef[vx + 3];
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
        this->triangleVertexA[vz] = vColor;
        this->triangleVertexB[vz] = vOverlayColor;
        this->triangleVertexC[vz] = vertC;
        if (vy == 0) {
            this->triangleColorA[vz] = underlayVertexColors[vColor];
            this->triangleColorB[vz] = underlayVertexColors[vOverlayColor];
            this->triangleColorC[vz] = underlayVertexColors[vertC];
            if (this->triangleTextureId != nullptr) {
                this->triangleTextureId[vz] = -1;
            }
        } else {
            this->triangleColorA[vz] = overlayVertexColors[vColor];
            this->triangleColorB[vz] = overlayVertexColors[vOverlayColor];
            this->triangleColorC[vz] = overlayVertexColors[vertC];
            if (this->triangleTextureId != nullptr) {
                this->triangleTextureId[vz] = overlayTexture;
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
    VERTEX_INDICES = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{1, 3, 5, 7}, jvm::JArray<jint>{1, 3, 5, 7}, jvm::JArray<jint>{1, 3, 5, 7}, jvm::JArray<jint>{1, 3, 5, 7, 6},
        jvm::JArray<jint>{1, 3, 5, 7, 6}, jvm::JArray<jint>{1, 3, 5, 7, 6}, jvm::JArray<jint>{1, 3, 5, 7, 6},
        jvm::JArray<jint>{1, 3, 5, 7, 2, 6}, jvm::JArray<jint>{1, 3, 5, 7, 2, 8}, jvm::JArray<jint>{1, 3, 5, 7, 2, 8},
        jvm::JArray<jint>{1, 3, 5, 7, 11, 12}, jvm::JArray<jint>{1, 3, 5, 7, 11, 12}, jvm::JArray<jint>{1, 3, 5, 7, 13, 14}};
    TRIANGLE_INDICES = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{0, 1, 2, 3, 0, 0, 1, 3}, jvm::JArray<jint>{1, 1, 2, 3, 1, 0, 1, 3}, jvm::JArray<jint>{0, 1, 2, 3, 1, 0, 1, 3},
        jvm::JArray<jint>{0, 0, 1, 2, 0, 0, 2, 4, 1, 0, 4, 3}, jvm::JArray<jint>{0, 0, 1, 4, 0, 0, 4, 3, 1, 1, 2, 4},
        jvm::JArray<jint>{0, 0, 4, 3, 1, 0, 1, 2, 1, 0, 2, 4}, jvm::JArray<jint>{0, 1, 2, 4, 1, 0, 1, 4, 1, 0, 4, 3},
        jvm::JArray<jint>{0, 4, 1, 2, 0, 4, 2, 5, 1, 0, 4, 5, 1, 0, 5, 3}, jvm::JArray<jint>{0, 4, 1, 2, 0, 4, 2, 3, 0, 4, 3, 5, 1, 0, 4, 5},
        jvm::JArray<jint>{0, 0, 4, 5, 1, 4, 1, 2, 1, 4, 2, 3, 1, 4, 3, 5}, jvm::JArray<jint>{0, 0, 1, 5, 0, 1, 4, 5, 0, 1, 2, 4, 1, 0, 5, 3, 1, 5, 4, 3, 1, 4, 2, 3},
        jvm::JArray<jint>{1, 0, 1, 5, 1, 1, 4, 5, 1, 1, 2, 4, 0, 0, 5, 3, 0, 5, 4, 3, 0, 4, 2, 3}, jvm::JArray<jint>{1, 0, 5, 4, 1, 0, 1, 5, 0, 0, 4, 3, 0, 4, 5, 3, 0, 5, 2, 3, 0, 1, 2, 5}};
}


} // namespace rt4
