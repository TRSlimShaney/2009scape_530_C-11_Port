#include "rt4/RawModel.h"

#include <cmath>

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/Entity.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/Js5.h"
#include "rt4/MathUtils.h"
#include "rt4/Model.h"
#include "rt4/ParticleSystem.h"
#include "rt4/SoftwareModel.h"
#include "rt4/TriangleNormal.h"
#include "rt4/VertexNormal.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> RawModel::SIN;
jvm::JArray<int> RawModel::COS;
jvm::JArray<int> RawModel::mergedVertexTagsA;
jvm::JArray<int> RawModel::mergedVertexTagsB;
int RawModel::mergeGeneration = 0;
int RawModel::pickScreenY = 0;
bool RawModel::allowInput = false;

RawModel::RawModel() {
}

RawModel::RawModel(jvm::JArray<int8_t> src) {
    if (src[src.length() - 1] == -1 && src[src.length() - 2] == -1) {
        decodeNew(src);
    } else {
        decodeOld(src);
    }
}

RawModel::RawModel(int vertexCount, int triangleCount, int texturedTriangleCount) {
    vertexX = jvm::JArray<int>(vertexCount);
    vertexY = jvm::JArray<int>(vertexCount);
    vertexZ = jvm::JArray<int>(vertexCount);
    vertexBones = jvm::JArray<int>(vertexCount);
    triangleVertexA = jvm::JArray<int>(triangleCount);
    triangleVertexB = jvm::JArray<int>(triangleCount);
    triangleVertexC = jvm::JArray<int>(triangleCount);
    triangleInfo = jvm::JArray<int8_t>(triangleCount);
    trianglePriorities = jvm::JArray<int8_t>(triangleCount);
    triangleAlpha = jvm::JArray<int8_t>(triangleCount);
    triangleColors = jvm::JArray<int16_t>(triangleCount);
    triangleTextures = jvm::JArray<int16_t>(triangleCount);
    triangleTextureIndex = jvm::JArray<int8_t>(triangleCount);
    triangleBones = jvm::JArray<int>(triangleCount);
}

RawModel::RawModel(jvm::JArray<jvm::Ref<RawModel> > models, int count) {
    bool keepInfo = false;
    bool keepPriorities = false;
    bool keepAlpha = false;
    bool keepBones = false;
    bool keepTextures = false;
    bool keepTextureIndex = false;
    vertexCount = 0;
    triangleCount = 0;
    texturedCount = 0;
    priority = (int8_t)-1;
    int i = 0;
    for (i = 0; i < count; i++) {
        jvm::Ref<RawModel> model = models[i];
        if (model != nullptr) {
            vertexCount += model->vertexCount;
            triangleCount += model->triangleCount;
            texturedCount += model->texturedCount;
            if (model->trianglePriorities == nullptr) {
                if (priority == -1) {
                    priority = model->priority;
                }
                if (priority != model->priority) {
                    keepPriorities = true;
                }
            } else {
                keepPriorities = true;
            }
            keepInfo |= model->triangleInfo != nullptr;
            keepAlpha |= model->triangleAlpha != nullptr;
            keepBones |= model->triangleBones != nullptr;
            keepTextures |= model->triangleTextures != nullptr;
            keepTextureIndex |= model->triangleTextureIndex != nullptr;
        }
    }
    vertexX = jvm::JArray<int>(vertexCount);
    vertexY = jvm::JArray<int>(vertexCount);
    vertexZ = jvm::JArray<int>(vertexCount);
    vertexBones = jvm::JArray<int>(vertexCount);
    vertexSources = jvm::JArray<int16_t>(vertexCount);
    triangleVertexA = jvm::JArray<int>(triangleCount);
    triangleVertexB = jvm::JArray<int>(triangleCount);
    triangleVertexC = jvm::JArray<int>(triangleCount);
    if (keepInfo) {
        triangleInfo = jvm::JArray<int8_t>(triangleCount);
    }
    if (keepPriorities) {
        trianglePriorities = jvm::JArray<int8_t>(triangleCount);
    }
    if (keepAlpha) {
        triangleAlpha = jvm::JArray<int8_t>(triangleCount);
    }
    if (keepBones) {
        triangleBones = jvm::JArray<int>(triangleCount);
    }
    if (keepTextures) {
        triangleTextures = jvm::JArray<int16_t>(triangleCount);
    }
    if (keepTextureIndex) {
        triangleTextureIndex = jvm::JArray<int8_t>(triangleCount);
    }
    triangleColors = jvm::JArray<int16_t>(triangleCount);
    triangleSources = jvm::JArray<int16_t>(triangleCount);
    if (texturedCount > 0) {
        textureTypes = jvm::JArray<int8_t>(texturedCount);
        textureFacesP = jvm::JArray<int16_t>(texturedCount);
        textureFacesM = jvm::JArray<int16_t>(texturedCount);
        textureFacesN = jvm::JArray<int16_t>(texturedCount);
        texturesScaleX = jvm::JArray<int16_t>(texturedCount);
        texturesScaleY = jvm::JArray<int16_t>(texturedCount);
        texturesScaleZ = jvm::JArray<int16_t>(texturedCount);
        textureRotationY = jvm::JArray<int8_t>(texturedCount);
        textureDirection = jvm::JArray<int8_t>(texturedCount);
        textureSpeed = jvm::JArray<int8_t>(texturedCount);
        textureTransU = jvm::JArray<int8_t>(texturedCount);
        textureTransV = jvm::JArray<int8_t>(texturedCount);
    }
    vertexCount = 0;
    triangleCount = 0;
    texturedCount = 0;
    for (i = 0; i < count; i++) {
        int16_t sourceBit = (int16_t)(jvm::ishl(0x1, i));
        jvm::Ref<RawModel> other = models[i];
        if (other != nullptr) {
            int t = 0;
            for (t = 0; t < other->triangleCount; t++) {
                if (keepInfo && other->triangleInfo != nullptr) {
                    triangleInfo[triangleCount] = other->triangleInfo[t];
                }
                if (keepPriorities) {
                    if (other->trianglePriorities == nullptr) {
                        trianglePriorities[triangleCount] = other->priority;
                    } else {
                        trianglePriorities[triangleCount] = other->trianglePriorities[t];
                    }
                }
                if (keepAlpha && other->triangleAlpha != nullptr) {
                    triangleAlpha[triangleCount] = other->triangleAlpha[t];
                }
                if (keepBones && other->triangleBones != nullptr) {
                    triangleBones[triangleCount] = other->triangleBones[t];
                }
                if (keepTextures) {
                    if (other->triangleTextures == nullptr) {
                        triangleTextures[triangleCount] = (int16_t)-1;
                    } else {
                        triangleTextures[triangleCount] = other->triangleTextures[t];
                    }
                }
                if (keepTextureIndex) {
                    if ((other->triangleTextureIndex == nullptr) || (other->triangleTextureIndex[t] == -1)) {
                        triangleTextureIndex[triangleCount] = (int8_t)-1;
                    } else {
                        triangleTextureIndex[triangleCount] = (int8_t)(other->triangleTextureIndex[t] + texturedCount);
                    }
                }
                triangleColors[triangleCount] = other->triangleColors[t];
                triangleSources[triangleCount] = sourceBit;
                triangleVertexA[triangleCount] = addVertex(other, other->triangleVertexA[t], sourceBit);
                triangleVertexB[triangleCount] = addVertex(other, other->triangleVertexB[t], sourceBit);
                triangleVertexC[triangleCount] = addVertex(other, other->triangleVertexC[t], sourceBit);
                triangleCount++;
            }
            for (t = 0; t < other->texturedCount; t++) {
                int8_t type = textureTypes[texturedCount] = other->textureTypes[t];
                if (type == 0) {
                    textureFacesP[texturedCount] = (int16_t)addVertex(other, (int)other->textureFacesP[t], sourceBit);
                    textureFacesM[texturedCount] = (int16_t)addVertex(other, (int)other->textureFacesM[t], sourceBit);
                    textureFacesN[texturedCount] = (int16_t)addVertex(other, (int)other->textureFacesN[t], sourceBit);
                } else if (type >= 1 && type <= 3) {
                    textureFacesP[texturedCount] = other->textureFacesP[t];
                    textureFacesM[texturedCount] = other->textureFacesM[t];
                    textureFacesN[texturedCount] = other->textureFacesN[t];
                    texturesScaleX[texturedCount] = other->texturesScaleX[t];
                    texturesScaleY[texturedCount] = other->texturesScaleY[t];
                    texturesScaleZ[texturedCount] = other->texturesScaleZ[t];
                    textureRotationY[texturedCount] = other->textureRotationY[t];
                    textureDirection[texturedCount] = other->textureDirection[t];
                    textureSpeed[texturedCount] = other->textureSpeed[t];
                } else if (type == 2) {
                    textureTransU[texturedCount] = other->textureTransU[t];
                    textureTransV[texturedCount] = other->textureTransV[t];
                }
                texturedCount++;
            }
        }
    }
}

RawModel::RawModel(jvm::Ref<RawModel> other, bool reuseVertices, bool reuseColors, bool reuseTextures, bool reuseNormals) {
    vertexCount = other->vertexCount;
    triangleCount = other->triangleCount;
    texturedCount = other->texturedCount;
    if (reuseVertices) {
        vertexX = other->vertexX;
        vertexY = other->vertexY;
        vertexZ = other->vertexZ;
    } else {
        vertexX = jvm::JArray<int>(vertexCount);
        vertexY = jvm::JArray<int>(vertexCount);
        vertexZ = jvm::JArray<int>(vertexCount);
        jvm::arraycopy(other->vertexX, 0, vertexX, 0, vertexCount);
        jvm::arraycopy(other->vertexY, 0, vertexY, 0, vertexCount);
        jvm::arraycopy(other->vertexZ, 0, vertexZ, 0, vertexCount);
    }
    if (reuseColors) {
        triangleColors = other->triangleColors;
    } else {
        triangleColors = jvm::JArray<int16_t>(triangleCount);
        jvm::arraycopy(other->triangleColors, 0, triangleColors, 0, triangleCount);
    }
    if (reuseTextures || (other->triangleTextures == nullptr)) {
        triangleTextures = other->triangleTextures;
    } else {
        triangleTextures = jvm::JArray<int16_t>(triangleCount);
        jvm::arraycopy(other->triangleTextures, 0, triangleTextures, 0, triangleCount);
    }
    triangleAlpha = other->triangleAlpha;
    triangleVertexA = other->triangleVertexA;
    triangleVertexB = other->triangleVertexB;
    triangleVertexC = other->triangleVertexC;
    triangleInfo = other->triangleInfo;
    trianglePriorities = other->trianglePriorities;
    triangleTextureIndex = other->triangleTextureIndex;
    priority = other->priority;
    textureTypes = other->textureTypes;
    textureFacesP = other->textureFacesP;
    textureFacesM = other->textureFacesM;
    textureFacesN = other->textureFacesN;
    texturesScaleX = other->texturesScaleX;
    texturesScaleY = other->texturesScaleY;
    texturesScaleZ = other->texturesScaleZ;
    textureRotationY = other->textureRotationY;
    textureDirection = other->textureDirection;
    textureSpeed = other->textureSpeed;
    textureTransU = other->textureTransU;
    textureTransV = other->textureTransV;
    vertexBones = other->vertexBones;
    triangleBones = other->triangleBones;
    boneVertices = other->boneVertices;
    boneTriangles = other->boneTriangles;
    vertexNormals = other->vertexNormals;
    triangleNormals = other->triangleNormals;
    mergedNormals = other->mergedNormals;
    ambient = other->ambient;
    contrast = other->contrast;
}

RawModel::~RawModel() {
}

int RawModel::interpolateHeight(jvm::JArray<jvm::JArray<int> > heightmap, int fineX, int fineZ) {
    int tileX = fineX >> 7;
    int tileZ = fineZ >> 7;
    if ((tileX < 0) || (tileZ < 0) || (tileX >= heightmap.length()) || (tileZ >= heightmap[0].length())) {
        return 0;
    }
    int fracX = fineX & 0x7F;
    int fracZ = fineZ & 0x7F;
    int topInterp = (heightmap[tileX][tileZ] * (128 - fracX) + heightmap[tileX + 1][tileZ] * fracX) >> 7;
    int bottomInterp = (heightmap[tileX][tileZ + 1] * (128 - fracX) + heightmap[tileX + 1][tileZ + 1] * fracX) >> 7;
    return (topInterp * (128 - fracZ) + bottomInterp * fracZ) >> 7;
}

jvm::Ref<RawModel> RawModel::create(jvm::Ref<Js5> archive, int id) {
    jvm::JArray<int8_t> data = archive->fetchFile(id, 0);
    return data == nullptr ? jvm::Ref<RawModel>() : jvm::jnew<RawModel>(data);
}

void RawModel::negateXz() {
    for (int v = 0; v < vertexCount; v++) {
        vertexX[v] = -vertexX[v];
        vertexZ[v] = -vertexZ[v];
    }
    invalidate();
}

void RawModel::swapXz() {
    for (int v = 0; v < vertexCount; v++) {
        int temp = vertexX[v];
        vertexX[v] = vertexZ[v];
        vertexZ[v] = -temp;
    }
    invalidate();
}

void RawModel::rotate(int theta) {
    int sin = SIN[theta];
    int cos = COS[theta];
    for (int v = 0; v < vertexCount; v++) {
        int temp = (vertexY[v] * sin + vertexX[v] * cos) >> 16;
        vertexY[v] = (vertexY[v] * cos - vertexX[v] * sin) >> 16;
        vertexX[v] = temp;
    }
    invalidate();
}

void RawModel::calculateBounds() {
    if (boundsValid) {
        return;
    }
    boundsValid = true;
    int minX = 32767;
    int minY = 32767;
    int minZ = 32767;
    int maxX = -32768;
    int maxY = -32768;
    int maxZ = -32768;
    for (int v = 0; v < vertexCount; v++) {
        int x = vertexX[v];
        int y = vertexY[v];
        int z = vertexZ[v];
        if (x < minX) {
            minX = x;
        }
        if (x > maxX) {
            maxX = x;
        }
        if (y < minY) {
            minY = y;
        }
        if (y > maxY) {
            maxY = y;
        }
        if (z < minZ) {
            minZ = z;
        }
        if (z > maxZ) {
            maxZ = z;
        }
    }
    this->minX = (int16_t)minX;
    this->maxX = (int16_t)maxX;
    this->minY = (int16_t)minY;
    this->maxY = (int16_t)maxY;
    this->minZ = (int16_t)minZ;
    this->maxZ = (int16_t)maxZ;
}

void RawModel::resize(int x, int y, int z) {
    for (int v = 0; v < vertexCount; v++) {
        vertexX[v] = vertexX[v] * x / 128;
        vertexY[v] = vertexY[v] * y / 128;
        vertexZ[v] = vertexZ[v] * z / 128;
    }
    invalidate();
}

jvm::Ref<Entity> RawModel::createModel() {
    return createModel((int)ambient, (int)contrast, -50, -10, -50);
}

int RawModel::addVertex(jvm::Ref<RawModel> m, int vertex, int16_t source) {
    int x = m->vertexX[vertex];
    int y = m->vertexY[vertex];
    int z = m->vertexZ[vertex];
    for (int i = 0; i < vertexCount; i++) {
        if (x == vertexX[i] && y == vertexY[i] && z == vertexZ[i]) {
            vertexSources[i] |= source;
            return i;
        }
    }
    vertexX[vertexCount] = x;
    vertexY[vertexCount] = y;
    vertexZ[vertexCount] = z;
    vertexSources[vertexCount] = source;
    if (m->vertexBones != nullptr) {
        vertexBones[vertexCount] = m->vertexBones[vertex];
    }
    return vertexCount++;
}

void RawModel::alignToTerrain(jvm::JArray<jvm::JArray<int> > heightmap, int centerX, int baseHeight, int centerZ, int sizeX, int sizeZ) {
    int negHalfX = -sizeX / 2;
    int negHalfZ = -sizeZ / 2;
    int heightSW = interpolateHeight(heightmap, centerX + negHalfX, centerZ + negHalfZ);
    int halfX = sizeX / 2;
    int negHalfZ2 = -sizeZ / 2;
    int heightSE = interpolateHeight(heightmap, centerX + halfX, centerZ + negHalfZ2);
    int negHalfX2 = -sizeX / 2;
    int halfZ = sizeZ / 2;
    int heightNW = interpolateHeight(heightmap, centerX + negHalfX2, centerZ + halfZ);
    int halfX2 = sizeX / 2;
    int halfZ2 = sizeZ / 2;
    int heightNE = interpolateHeight(heightmap, centerX + halfX2, centerZ + halfZ2);
    int minSouth = heightSW < heightSE ? heightSW : heightSE;
    int minNorth = heightNW < heightNE ? heightNW : heightNE;
    int minEast = heightSE < heightNE ? heightSE : heightNE;
    int minWest = heightSW < heightNW ? heightSW : heightNW;
    if (sizeZ != 0) {
        int rollAngle = jvm::d2i((std::atan2((double)(minSouth - minNorth), (double)sizeZ) * 325.95)) & 0x7FF;
        if (rollAngle != 0) {
            rotateX(rollAngle);
        }
    }
    if (sizeX != 0) {
        int pitchAngle = jvm::d2i((std::atan2((double)(minWest - minEast), (double)sizeX) * 325.95)) & 0x7FF;
        if (pitchAngle != 0) {
            rotate(pitchAngle);
        }
    }
    int avgHeight = heightSW + heightNE;
    if (heightSE + heightNW < avgHeight) {
        avgHeight = heightSE + heightNW;
    }
    avgHeight = (avgHeight >> 1) - baseHeight;
    if (avgHeight != 0) {
        translate(0, avgHeight, 0);
    }
}

void RawModel::render(int yaw, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int offsetX, int offsetY, int offsetZ, int64_t key, int bitset, jvm::Ref<ParticleSystem> particleSystem) {
}

void RawModel::calculateNormals() {
    if (vertexNormals != nullptr) {
        return;
    }
    vertexNormals = jvm::JArray<jvm::Ref<VertexNormal> >(vertexCount);
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        vertexNormals[i] = jvm::jnew<VertexNormal>();
    }
    for (i = 0; i < triangleCount; i++) {
        int vA = triangleVertexA[i];
        int vB = triangleVertexB[i];
        int vC = triangleVertexC[i];
        int dxAB = vertexX[vB] - vertexX[vA];
        int dyAB = vertexY[vB] - vertexY[vA];
        int dzAB = vertexZ[vB] - vertexZ[vA];
        int dxAC = vertexX[vC] - vertexX[vA];
        int dyAC = vertexY[vC] - vertexY[vA];
        int dzAC = vertexZ[vC] - vertexZ[vA];
        int nx = dyAB * dzAC - dyAC * dzAB;
        int ny = dzAB * dxAC - dzAC * dxAB;
        int nz = 0;
        for (nz = dxAB * dyAC - dxAC * dyAB; (nx > 8192) || (ny > 8192) || (nz > 8192) || (nx < -8192) || (ny < -8192) || (nz < -8192); nz >>= 1) {
            nx >>= 1;
            ny >>= 1;
        }
        int length = jvm::d2i(std::sqrt((double)(nx * nx + ny * ny + nz * nz)));
        if (length <= 0) {
            length = 1;
        }
        nx = jvm::idiv(nx * 256, length);
        ny = jvm::idiv(ny * 256, length);
        nz = jvm::idiv(nz * 256, length);
        int8_t info = 0;
        if (triangleInfo == nullptr) {
            info = (int8_t)0;
        } else {
            info = triangleInfo[i];
        }
        if (info == 0) {
            jvm::Ref<VertexNormal> n1 = vertexNormals[vA];
            n1->x += nx;
            n1->y += ny;
            n1->z += nz;
            n1->magnitude++;
            jvm::Ref<VertexNormal> n2 = vertexNormals[vB];
            n2->x += nx;
            n2->y += ny;
            n2->z += nz;
            n2->magnitude++;
            jvm::Ref<VertexNormal> n3 = vertexNormals[vC];
            n3->x += nx;
            n3->y += ny;
            n3->z += nz;
            n3->magnitude++;
        } else if (info == 1) {
            if (triangleNormals == nullptr) {
                triangleNormals = jvm::JArray<jvm::Ref<TriangleNormal> >(triangleCount);
            }
            jvm::Ref<TriangleNormal> n = triangleNormals[i] = jvm::jnew<TriangleNormal>();
            n->x = nx;
            n->y = ny;
            n->z = nz;
        }
    }
}

void RawModel::retexture(int16_t src, int16_t dest) {
    if (triangleTextures == nullptr) {
        return;
    }
    for (int i = 0; i < triangleCount; i++) {
        if (triangleTextures[i] == src) {
            triangleTextures[i] = dest;
        }
    }
}

jvm::Ref<RawModel> RawModel::placeOnTerrain(int orientation, int sizeParam, jvm::JArray<jvm::JArray<int> > heightmap, jvm::JArray<jvm::JArray<int> > heightmap2, int fineX, int baseHeight, int fineZ) {
    calculateBounds();
    int westEdge = fineX + minX;
    int eastEdge = fineX + maxX;
    int southEdge = fineZ + minZ;
    int northEdge = fineZ + maxZ;
    if (((orientation == 1) || (orientation == 2) || (orientation == 3) || (orientation == 5)) && ((westEdge < 0) || ((eastEdge + 128) >> 7 >= heightmap.length()) || (southEdge < 0) || ((northEdge + 128) >> 7 >= heightmap[0].length()))) {
        return jvm::Ref<RawModel>(this);
    }
    if ((orientation == 4) || (orientation == 5)) {
        if (heightmap2 == nullptr) {
            return jvm::Ref<RawModel>(this);
        }
        if ((westEdge < 0) || ((eastEdge + 128) >> 7 >= heightmap2.length()) || (southEdge < 0) || ((northEdge + 128) >> 7 >= heightmap2[0].length())) {
            return jvm::Ref<RawModel>(this);
        }
    } else {
        westEdge >>= 7;
        eastEdge = (eastEdge + 127) >> 7;
        southEdge >>= 7;
        northEdge = (northEdge + 127) >> 7;
        if (heightmap[westEdge][southEdge] == baseHeight && heightmap[eastEdge][southEdge] == baseHeight && heightmap[westEdge][northEdge] == baseHeight && heightmap[eastEdge][northEdge] == baseHeight) {
            return jvm::Ref<RawModel>(this);
        }
    }
    jvm::Ref<RawModel> m = jvm::jnew<RawModel>();
    m->vertexCount = vertexCount;
    m->triangleCount = triangleCount;
    m->texturedCount = texturedCount;
    m->triangleVertexA = triangleVertexA;
    m->triangleVertexB = triangleVertexB;
    m->triangleVertexC = triangleVertexC;
    m->triangleInfo = triangleInfo;
    m->trianglePriorities = trianglePriorities;
    m->triangleAlpha = triangleAlpha;
    m->triangleTextureIndex = triangleTextureIndex;
    m->triangleColors = triangleColors;
    m->triangleTextures = triangleTextures;
    m->priority = priority;
    m->textureTypes = textureTypes;
    m->textureFacesP = textureFacesP;
    m->textureFacesM = textureFacesM;
    m->textureFacesN = textureFacesN;
    m->texturesScaleX = texturesScaleX;
    m->texturesScaleY = texturesScaleY;
    m->texturesScaleZ = texturesScaleZ;
    m->textureRotationY = textureRotationY;
    m->textureDirection = textureDirection;
    m->textureSpeed = textureSpeed;
    m->textureTransU = textureTransU;
    m->textureTransV = textureTransV;
    m->vertexBones = vertexBones;
    m->triangleBones = triangleBones;
    m->boneVertices = boneVertices;
    m->boneTriangles = boneTriangles;
    m->ambient = ambient;
    m->contrast = contrast;
    m->vertexNormals = vertexNormals;
    m->triangleNormals = triangleNormals;
    m->mergedNormals = mergedNormals;
    if (orientation == 3) {
        m->vertexX = ArrayUtils::copyOfNullable(vertexX);
        m->vertexY = ArrayUtils::copyOfNullable(vertexY);
        m->vertexZ = ArrayUtils::copyOfNullable(vertexZ);
    } else {
        m->vertexX = vertexX;
        m->vertexY = jvm::JArray<int>(m->vertexCount);
        m->vertexZ = vertexZ;
    }
    int v = 0;
    int vx = 0;
    int vz = 0;
    int fracX = 0;
    int fracZ = 0;
    int tileX = 0;
    int tileZ = 0;
    int topInterp = 0;
    int bottomInterp = 0;
    int interpHeight = 0;
    if (orientation == 1) {
        for (v = 0; v < m->vertexCount; v++) {
            vx = vertexX[v] + fineX;
            vz = vertexZ[v] + fineZ;
            fracX = vx & 0x7F;
            fracZ = vz & 0x7F;
            tileX = vx >> 7;
            tileZ = vz >> 7;
            topInterp = (heightmap[tileX][tileZ] * (128 - fracX) + heightmap[tileX + 1][tileZ] * fracX) >> 7;
            bottomInterp = (heightmap[tileX][tileZ + 1] * (128 - fracX) + heightmap[tileX + 1][tileZ + 1] * fracX) >> 7;
            interpHeight = (topInterp * (128 - fracZ) + bottomInterp * fracZ) >> 7;
            m->vertexY[v] = vertexY[v] + interpHeight - baseHeight;
        }
    } else {
        int finalHeight = 0;
        if (orientation == 2) {
            for (v = 0; v < m->vertexCount; v++) {
                vx = jvm::idiv((vertexY[v] << 16), minY);
                if (vx < sizeParam) {
                    vz = vertexX[v] + fineX;
                    fracX = vertexZ[v] + fineZ;
                    fracZ = vz & 0x7F;
                    tileX = fracX & 0x7F;
                    tileZ = vz >> 7;
                    topInterp = fracX >> 7;
                    bottomInterp = (heightmap[tileZ][topInterp] * (128 - fracZ) + heightmap[tileZ + 1][topInterp] * fracZ) >> 7;
                    interpHeight = (heightmap[tileZ][topInterp + 1] * (128 - fracZ) + heightmap[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                    finalHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                    m->vertexY[v] = vertexY[v] + jvm::idiv((finalHeight - baseHeight) * (sizeParam - vx), sizeParam);
                } else {
                    m->vertexY[v] = vertexY[v];
                }
            }
        } else if (orientation == 3) {
            v = (sizeParam & 0xFF) * 4;
            vx = ((sizeParam >> 8) & 0xFF) * 4;
            alignToTerrain(heightmap, fineX, baseHeight, fineZ, v, vx);
        } else if (orientation == 4) {
            v = maxY - minY;
            for (vx = 0; vx < vertexCount; vx++) {
                vz = vertexX[vx] + fineX;
                fracX = vertexZ[vx] + fineZ;
                fracZ = vz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = vz >> 7;
                topInterp = fracX >> 7;
                bottomInterp = (heightmap2[tileZ][topInterp] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp] * fracZ) >> 7;
                interpHeight = (heightmap2[tileZ][topInterp + 1] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                finalHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                m->vertexY[vx] = vertexY[vx] + finalHeight + v - baseHeight;
            }
        } else if (orientation == 5) {
            v = maxY - minY;
            for (vx = 0; vx < vertexCount; vx++) {
                vz = vertexX[vx] + fineX;
                fracX = vertexZ[vx] + fineZ;
                fracZ = vz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = vz >> 7;
                topInterp = fracX >> 7;
                bottomInterp = (heightmap[tileZ][topInterp] * (128 - fracZ) + heightmap[tileZ + 1][topInterp] * fracZ) >> 7;
                interpHeight = (heightmap[tileZ][topInterp + 1] * (128 - fracZ) + heightmap[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                finalHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                bottomInterp = (heightmap2[tileZ][topInterp] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp] * fracZ) >> 7;
                interpHeight = (heightmap2[tileZ][topInterp + 1] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                int bridgeHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                int heightDiff = finalHeight - bridgeHeight;
                m->vertexY[vx] = ((jvm::idiv((vertexY[vx] << 8), v) * heightDiff) >> 8) - (baseHeight - finalHeight);
            }
        }
    }
    boundsValid = false;
    return m;
}

jvm::Ref<SoftwareModel> RawModel::createSoftwareModel(int ambient, int contrast) {
    return jvm::jnew<SoftwareModel>(jvm::Ref<RawModel>(this), ambient, contrast, -50, -10, -50);
}

void RawModel::updateModel(int yaw, int x, int y, int z, int bitset) {
}

void RawModel::translate(int x, int y, int z) {
    for (int v = 0; v < vertexCount; v++) {
        vertexX[v] += x;
        vertexY[v] += y;
        vertexZ[v] += z;
    }
    invalidate();
}

void RawModel::negateZAndReverseFaces() {
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        vertexZ[i] = -vertexZ[i];
    }
    for (i = 0; i < triangleCount; i++) {
        int temp = triangleVertexA[i];
        triangleVertexA[i] = triangleVertexC[i];
        triangleVertexC[i] = temp;
    }
    invalidate();
}

bool RawModel::canMerge() {
    return true;
}

void RawModel::decodeNew(jvm::JArray<int8_t> src) {
    jvm::Ref<Buffer> buffer1 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer2 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer3 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer4 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer5 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer6 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer7 = jvm::jnew<Buffer>(src);
    buffer1->offset = src.length() - 23;
    int vertexCount = buffer1->g2();
    int triangleCount = buffer1->g2();
    int texturedCount = buffer1->g1();
    int hasInfo = buffer1->g1();
    bool hasTriangleInfo = (hasInfo & 0x1) == 1;
    bool hasParticleEmitters = (hasInfo & 0x2) == 2;
    int priority = buffer1->g1();
    int hasAlpha = buffer1->g1();
    int hasTriangleBones = buffer1->g1();
    int hasTextures = buffer1->g1();
    int hasVertexBones = buffer1->g1();
    int dxDataLength = buffer1->g2();
    int dyDataLength = buffer1->g2();
    int dzDataLength = buffer1->g2();
    int vertexIndexDataLength = buffer1->g2();
    int triangleTextureDataLength = buffer1->g2();
    int simpleTextureFaceCount = 0;
    int complexTextureFaceCount = 0;
    int cubeTextureFaceCount = 0;
    if (texturedCount > 0) {
        textureTypes = jvm::JArray<int8_t>(texturedCount);
        buffer1->offset = 0;
        for (int i = 0; i < texturedCount; i++) {
            int8_t type = textureTypes[i] = buffer1->g1b();
            if (type == 0) {
                simpleTextureFaceCount++;
            } else if (type >= 1 && type <= 3) {
                complexTextureFaceCount++;
            }
            if (type == 2) {
                cubeTextureFaceCount++;
            }
        }
    }
    int offset = texturedCount + vertexCount;
    int triangleInfoDataOffset = offset;
    if (hasTriangleInfo) {
        offset += triangleCount;
    }
    int triangleTypeDataOffset = offset;
    offset += triangleCount;
    int trianglePriorityDataOffset = offset;
    if (priority == 255) {
        offset += triangleCount;
    }
    int triangleBonesDataOffset = offset;
    if (hasTriangleBones == 1) {
        offset += triangleCount;
    }
    int vertexBonesDataOffset = offset;
    if (hasVertexBones == 1) {
        offset += vertexCount;
    }
    int triangleAlphaDataOffset = offset;
    if (hasAlpha == 1) {
        offset += triangleCount;
    }
    int vertexIndexDataOffset = offset;
    offset += vertexIndexDataLength;
    int triangleTexturesDataOffset = offset;
    if (hasTextures == 1) {
        offset += triangleCount * 2;
    }
    int triangleTextureIndexDataOffset = offset;
    offset += triangleTextureDataLength;
    int triangleColorDataOffset = offset;
    offset += triangleCount * 2;
    int dxDataOffset = offset;
    offset += dxDataLength;
    int dyDataOffset = offset;
    offset += dyDataLength;
    int dzDataOffset = offset;
    offset += dzDataLength;
    int simplePmnDataOffset = offset;
    offset += simpleTextureFaceCount * 6;
    int complexPmnDataOffset = offset;
    offset += complexTextureFaceCount * 6;
    int complexScaleDataOffset = offset;
    offset += complexTextureFaceCount * 6;
    int complexRotationDataOffset = offset;
    offset += complexTextureFaceCount;
    int cube1DataOffset = offset;
    offset += complexTextureFaceCount;
    int cube2DataOffset = offset;
    offset += complexTextureFaceCount + cubeTextureFaceCount * 2;
    this->vertexCount = vertexCount;
    this->triangleCount = triangleCount;
    this->texturedCount = texturedCount;
    vertexX = jvm::JArray<int>(vertexCount);
    vertexY = jvm::JArray<int>(vertexCount);
    vertexZ = jvm::JArray<int>(vertexCount);
    triangleVertexA = jvm::JArray<int>(triangleCount);
    triangleVertexB = jvm::JArray<int>(triangleCount);
    triangleVertexC = jvm::JArray<int>(triangleCount);
    if (hasVertexBones == 1) {
        vertexBones = jvm::JArray<int>(vertexCount);
    }
    if (hasTriangleInfo) {
        triangleInfo = jvm::JArray<int8_t>(triangleCount);
    }
    if (priority == 255) {
        trianglePriorities = jvm::JArray<int8_t>(triangleCount);
    } else {
        this->priority = (int8_t)priority;
    }
    if (hasAlpha == 1) {
        triangleAlpha = jvm::JArray<int8_t>(triangleCount);
    }
    if (hasTriangleBones == 1) {
        triangleBones = jvm::JArray<int>(triangleCount);
    }
    if (hasTextures == 1) {
        triangleTextures = jvm::JArray<int16_t>(triangleCount);
    }
    if (hasTextures == 1 && texturedCount > 0) {
        triangleTextureIndex = jvm::JArray<int8_t>(triangleCount);
    }
    triangleColors = jvm::JArray<int16_t>(triangleCount);
    if (texturedCount > 0) {
        textureFacesP = jvm::JArray<int16_t>(texturedCount);
        textureFacesM = jvm::JArray<int16_t>(texturedCount);
        textureFacesN = jvm::JArray<int16_t>(texturedCount);
        if (complexTextureFaceCount > 0) {
            texturesScaleX = jvm::JArray<int16_t>(complexTextureFaceCount);
            texturesScaleY = jvm::JArray<int16_t>(complexTextureFaceCount);
            texturesScaleZ = jvm::JArray<int16_t>(complexTextureFaceCount);
            textureRotationY = jvm::JArray<int8_t>(complexTextureFaceCount);
            textureDirection = jvm::JArray<int8_t>(complexTextureFaceCount);
            textureSpeed = jvm::JArray<int8_t>(complexTextureFaceCount);
        }
        if (cubeTextureFaceCount > 0) {
            textureTransU = jvm::JArray<int8_t>(cubeTextureFaceCount);
            textureTransV = jvm::JArray<int8_t>(cubeTextureFaceCount);
        }
    }
    buffer1->offset = texturedCount;
    buffer2->offset = dxDataOffset;
    buffer3->offset = dyDataOffset;
    buffer4->offset = dzDataOffset;
    buffer5->offset = vertexBonesDataOffset;
    int prevVertexX = 0;
    int prevVertexY = 0;
    int prevVertexZ = 0;
    for (int v = 0; v < vertexCount; v++) {
        int flags = buffer1->g1();
        int dx = 0;
        if ((flags & 0x1) != 0) {
            dx = buffer2->gsmart();
        }
        int dy = 0;
        if ((flags & 0x2) != 0) {
            dy = buffer3->gsmart();
        }
        int dz = 0;
        if ((flags & 0x4) != 0) {
            dz = buffer4->gsmart();
        }
        vertexX[v] = prevVertexX + dx;
        vertexY[v] = prevVertexY + dy;
        vertexZ[v] = prevVertexZ + dz;
        prevVertexX = vertexX[v];
        prevVertexY = vertexY[v];
        prevVertexZ = vertexZ[v];
        if (hasVertexBones == 1) {
            vertexBones[v] = buffer5->g1();
        }
    }
    buffer1->offset = triangleColorDataOffset;
    buffer2->offset = triangleInfoDataOffset;
    buffer3->offset = trianglePriorityDataOffset;
    buffer4->offset = triangleAlphaDataOffset;
    buffer5->offset = triangleBonesDataOffset;
    buffer6->offset = triangleTexturesDataOffset;
    buffer7->offset = triangleTextureIndexDataOffset;
    for (int t = 0; t < triangleCount; t++) {
        triangleColors[t] = (int16_t)buffer1->g2();
        if (hasTriangleInfo) {
            triangleInfo[t] = buffer2->g1b();
        }
        if (priority == 255) {
            trianglePriorities[t] = buffer3->g1b();
        }
        if (hasAlpha == 1) {
            triangleAlpha[t] = buffer4->g1b();
        }
        if (hasTriangleBones == 1) {
            triangleBones[t] = buffer5->g1();
        }
        if (hasTextures == 1) {
            triangleTextures[t] = (int16_t)(buffer6->g2() - 1);
        }
        if (triangleTextureIndex != nullptr) {
            if (triangleTextures[t] == -1) {
                triangleTextureIndex[t] = (int8_t)-1;
            } else {
                triangleTextureIndex[t] = (int8_t)(buffer7->g1() - 1);
            }
        }
    }
    buffer1->offset = vertexIndexDataOffset;
    buffer2->offset = triangleTypeDataOffset;
    int a = 0;
    int b = 0;
    int c = 0;
    int last = 0;
    for (int t = 0; t < triangleCount; t++) {
        int type = buffer2->g1();
        if (type == 1) {
            a = buffer1->gsmart() + last;
            b = buffer1->gsmart() + a;
            c = buffer1->gsmart() + b;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b;
            triangleVertexC[t] = c;
        } else if (type == 2) {
            b = c;
            c = buffer1->gsmart() + last;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b;
            triangleVertexC[t] = c;
        } else if (type == 3) {
            a = c;
            c = buffer1->gsmart() + last;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b;
            triangleVertexC[t] = c;
        } else if (type == 4) {
            int b0 = a;
            a = b;
            b = b0;
            c = buffer1->gsmart() + last;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b0;
            triangleVertexC[t] = c;
        }
    }
    buffer1->offset = simplePmnDataOffset;
    buffer2->offset = complexPmnDataOffset;
    buffer3->offset = complexScaleDataOffset;
    buffer4->offset = complexRotationDataOffset;
    buffer5->offset = cube1DataOffset;
    buffer6->offset = cube2DataOffset;
    for (int t = 0; t < texturedCount; t++) {
        int type = textureTypes[t] & 0xFF;
        if (type == 0) {
            textureFacesP[t] = (int16_t)buffer1->g2();
            textureFacesM[t] = (int16_t)buffer1->g2();
            textureFacesN[t] = (int16_t)buffer1->g2();
        } else if (type == 1) {
            textureFacesP[t] = (int16_t)buffer2->g2();
            textureFacesM[t] = (int16_t)buffer2->g2();
            textureFacesN[t] = (int16_t)buffer2->g2();
            texturesScaleX[t] = (int16_t)buffer3->g2();
            texturesScaleY[t] = (int16_t)buffer3->g2();
            texturesScaleZ[t] = (int16_t)buffer3->g2();
            textureRotationY[t] = buffer4->g1b();
            textureDirection[t] = buffer5->g1b();
            textureSpeed[t] = buffer6->g1b();
        } else if (type == 2) {
            textureFacesP[t] = (int16_t)buffer2->g2();
            textureFacesM[t] = (int16_t)buffer2->g2();
            textureFacesN[t] = (int16_t)buffer2->g2();
            texturesScaleX[t] = (int16_t)buffer3->g2();
            texturesScaleY[t] = (int16_t)buffer3->g2();
            texturesScaleZ[t] = (int16_t)buffer3->g2();
            textureRotationY[t] = buffer4->g1b();
            textureDirection[t] = buffer5->g1b();
            textureSpeed[t] = buffer6->g1b();
            textureTransU[t] = buffer6->g1b();
            textureTransV[t] = buffer6->g1b();
        } else if (type == 3) {
            textureFacesP[t] = (int16_t)buffer2->g2();
            textureFacesM[t] = (int16_t)buffer2->g2();
            textureFacesN[t] = (int16_t)buffer2->g2();
            texturesScaleX[t] = (int16_t)buffer3->g2();
            texturesScaleY[t] = (int16_t)buffer3->g2();
            texturesScaleZ[t] = (int16_t)buffer3->g2();
            textureRotationY[t] = buffer4->g1b();
            textureDirection[t] = buffer5->g1b();
            textureSpeed[t] = buffer6->g1b();
        }
    }
    if (hasParticleEmitters) {
        buffer1->offset = offset;
        int particleEmittersLen = buffer1->g1();
        if (particleEmittersLen > 0) {
            buffer1->offset += particleEmittersLen * 4;
        }
        int particleEffectorsLen = buffer1->g1();
        if (particleEffectorsLen > 0) {
            buffer1->offset += particleEffectorsLen * 4;
        }
    }
}

jvm::Ref<RawModel> RawModel::shallowCopy() {
    jvm::Ref<RawModel> m = jvm::jnew<RawModel>();
    if (triangleInfo != nullptr) {
        m->triangleInfo = jvm::JArray<int8_t>(triangleCount);
        jvm::arraycopy(triangleInfo, 0, m->triangleInfo, 0, triangleCount);
    }
    m->vertexCount = vertexCount;
    m->triangleCount = triangleCount;
    m->texturedCount = texturedCount;
    m->vertexX = vertexX;
    m->vertexY = vertexY;
    m->vertexZ = vertexZ;
    m->triangleVertexA = triangleVertexA;
    m->triangleVertexB = triangleVertexB;
    m->triangleVertexC = triangleVertexC;
    m->trianglePriorities = trianglePriorities;
    m->triangleAlpha = triangleAlpha;
    m->triangleTextureIndex = triangleTextureIndex;
    m->triangleColors = triangleColors;
    m->triangleTextures = triangleTextures;
    m->priority = priority;
    m->textureTypes = textureTypes;
    m->textureFacesP = textureFacesP;
    m->textureFacesM = textureFacesM;
    m->textureFacesN = textureFacesN;
    m->texturesScaleX = texturesScaleX;
    m->texturesScaleY = texturesScaleY;
    m->texturesScaleZ = texturesScaleZ;
    m->textureRotationY = textureRotationY;
    m->textureDirection = textureDirection;
    m->textureSpeed = textureSpeed;
    m->textureTransU = textureTransU;
    m->textureTransV = textureTransV;
    m->vertexBones = vertexBones;
    m->triangleBones = triangleBones;
    m->boneVertices = boneVertices;
    m->boneTriangles = boneTriangles;
    m->vertexNormals = vertexNormals;
    m->triangleNormals = triangleNormals;
    m->ambient = ambient;
    m->contrast = contrast;
    return m;
}

int RawModel::addTriangle(int vertexA, int vertexB, int vertexC, int16_t color, int8_t alpha) {
    triangleVertexA[triangleCount] = vertexA;
    triangleVertexB[triangleCount] = vertexB;
    triangleVertexC[triangleCount] = vertexC;
    triangleInfo[triangleCount] = (int8_t)1;
    triangleTextureIndex[triangleCount] = (int8_t)-1;
    triangleColors[triangleCount] = color;
    triangleTextures[triangleCount] = (int16_t)-1;
    triangleAlpha[triangleCount] = alpha;
    return triangleCount++;
}

void RawModel::rotateX(int angle) {
    int sin = SIN[angle];
    int cos = COS[angle];
    for (int v = 0; v < vertexCount; v++) {
        int temp = (vertexY[v] * cos - vertexZ[v] * sin) >> 16;
        vertexZ[v] = (vertexY[v] * sin + vertexZ[v] * cos) >> 16;
        vertexY[v] = temp;
    }
    invalidate();
}

void RawModel::invalidate() {
    vertexNormals = nullptr;
    mergedNormals = nullptr;
    triangleNormals = nullptr;
    boundsValid = false;
}

jvm::Ref<Model> RawModel::createModel(int ambient, int contrast, int lightX, int lightY, int lightZ) {
    if (GlRenderer::enabled) {
        jvm::Ref<GlModel> model = jvm::jnew<GlModel>(jvm::Ref<RawModel>(this), ambient, contrast, true);
        model->createBones();
        return model;
    } else {
        return jvm::jnew<SoftwareModel>(jvm::Ref<RawModel>(this), ambient, contrast, lightX, lightY, lightZ);
    }
}

int RawModel::getMinY() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)minY;
}

void RawModel::resetBones() {
    vertexBones = nullptr;
    triangleBones = nullptr;
    boneVertices = nullptr;
    boneTriangles = nullptr;
}

void RawModel::mergeNormals(jvm::Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool markTriangles) {
    jvm::Ref<RawModel> m = jvm::jcast<RawModel>(other);
    m->calculateBounds();
    m->calculateNormals();
    mergeGeneration++;
    int mergeCount = 0;
    jvm::JArray<int> otherVertexX = m->vertexX;
    int otherVertexCount = m->vertexCount;
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        jvm::Ref<VertexNormal> normal = vertexNormals[i];
        if (normal->magnitude != 0) {
            int adjustedY = vertexY[i] - offsetY;
            if (adjustedY >= m->minY && adjustedY <= m->maxY) {
                int adjustedX = vertexX[i] - offsetX;
                if (adjustedX >= m->minX && adjustedX <= m->maxX) {
                    int adjustedZ = vertexZ[i] - offsetZ;
                    if (adjustedZ >= m->minZ && adjustedZ <= m->maxZ) {
                        for (int j = 0; j < otherVertexCount; j++) {
                            jvm::Ref<VertexNormal> otherNormal = m->vertexNormals[j];
                            if (adjustedX == otherVertexX[j] && adjustedZ == m->vertexZ[j] && adjustedY == m->vertexY[j] && otherNormal->magnitude != 0) {
                                if (mergedNormals == nullptr) {
                                    mergedNormals = jvm::JArray<jvm::Ref<VertexNormal> >(vertexCount);
                                }
                                if (m->mergedNormals == nullptr) {
                                    m->mergedNormals = jvm::JArray<jvm::Ref<VertexNormal> >(otherVertexCount);
                                }
                                jvm::Ref<VertexNormal> merged = mergedNormals[i];
                                if (merged == nullptr) {
                                    merged = mergedNormals[i] = jvm::jnew<VertexNormal>(normal);
                                }
                                jvm::Ref<VertexNormal> otherMerged = m->mergedNormals[j];
                                if (otherMerged == nullptr) {
                                    otherMerged = m->mergedNormals[j] = jvm::jnew<VertexNormal>(otherNormal);
                                }
                                merged->x += otherNormal->x;
                                merged->y += otherNormal->y;
                                merged->z += otherNormal->z;
                                merged->magnitude += otherNormal->magnitude;
                                otherMerged->x += normal->x;
                                otherMerged->y += normal->y;
                                otherMerged->z += normal->z;
                                otherMerged->magnitude += normal->magnitude;
                                mergeCount++;
                                mergedVertexTagsA[i] = mergeGeneration;
                                mergedVertexTagsB[j] = mergeGeneration;
                            }
                        }
                    }
                }
            }
        }
    }
    if ((mergeCount < 3) || !markTriangles) {
        return;
    }
    for (i = 0; i < triangleCount; i++) {
        if (mergedVertexTagsA[triangleVertexA[i]] == mergeGeneration && RawModel::mergedVertexTagsA[triangleVertexB[i]] == mergeGeneration && RawModel::mergedVertexTagsA[triangleVertexC[i]] == mergeGeneration) {
            if (triangleInfo == nullptr) {
                triangleInfo = jvm::JArray<int8_t>(triangleCount);
            }
            triangleInfo[i] = (int8_t)2;
        }
    }
    for (i = 0; i < m->triangleCount; i++) {
        if (mergedVertexTagsB[m->triangleVertexA[i]] == mergeGeneration && RawModel::mergedVertexTagsB[m->triangleVertexB[i]] == mergeGeneration && RawModel::mergedVertexTagsB[m->triangleVertexC[i]] == mergeGeneration) {
            if (m->triangleInfo == nullptr) {
                m->triangleInfo = jvm::JArray<int8_t>(m->triangleCount);
            }
            m->triangleInfo[i] = (int8_t)2;
        }
    }
}

void RawModel::rotate256() {
    int sin = SIN[256];
    int cos = COS[256];
    for (int i = 0; i < vertexCount; i++) {
        int y = (vertexZ[i] * sin + vertexX[i] * cos) >> 16;
        vertexZ[i] = (vertexZ[i] * cos - vertexX[i] * sin) >> 16;
        vertexX[i] = y;
    }
    invalidate();
}

void RawModel::createBones() {
    jvm::JArray<int> bonesLen;
    int maxBone = 0;
    int temp = 0;
    int i = 0;
    int bone = 0;
    if (vertexBones != nullptr) {
        bonesLen = jvm::JArray<int>(256);
        maxBone = 0;
        for (i = 0; i < vertexCount; i++) {
            bone = vertexBones[i];
            temp = bonesLen[bone]++;
            if (bone > maxBone) {
                maxBone = bone;
            }
        }
        boneVertices = jvm::JArray<jvm::JArray<int> >(maxBone + 1);
        for (i = 0; i <= maxBone; i++) {
            boneVertices[i] = jvm::JArray<int>(bonesLen[i]);
            bonesLen[i] = 0;
        }
        i = 0;
        while (i < vertexCount) {
            bone = vertexBones[i];
            [&]() -> int { jvm::JArray<int> seq1 = boneVertices[bone]; int seq2 = bonesLen[bone]++; return seq1[seq2] = i++; }();
        }
        vertexBones = nullptr;
    }
    if (triangleBones == nullptr) {
        return;
    }
    bonesLen = jvm::JArray<int>(256);
    maxBone = 0;
    for (i = 0; i < triangleCount; i++) {
        bone = triangleBones[i];
        temp = bonesLen[bone]++;
        if (bone > maxBone) {
            maxBone = bone;
        }
    }
    boneTriangles = jvm::JArray<jvm::JArray<int> >(maxBone + 1);
    for (i = 0; i <= maxBone; i++) {
        boneTriangles[i] = jvm::JArray<int>(bonesLen[i]);
        bonesLen[i] = 0;
    }
    i = 0;
    while (i < triangleCount) {
        bone = triangleBones[i];
        [&]() -> int { jvm::JArray<int> seq3 = boneTriangles[bone]; int seq4 = bonesLen[bone]++; return seq3[seq4] = i++; }();
    }
    triangleBones = nullptr;
}

void RawModel::rotateXYZ(int rotX, int rotY, int rotZ) {
    int sin = 0;
    int cos = 0;
    int v = 0;
    int temp = 0;
    if (rotZ != 0) {
        sin = SIN[rotZ];
        cos = COS[rotZ];
        for (v = 0; v < vertexCount; v++) {
            temp = (vertexY[v] * sin + vertexX[v] * cos) >> 16;
            vertexY[v] = (vertexY[v] * cos - vertexX[v] * sin) >> 16;
            vertexX[v] = temp;
        }
    }
    if (rotX != 0) {
        sin = SIN[rotX];
        cos = COS[rotX];
        for (v = 0; v < vertexCount; v++) {
            temp = (vertexY[v] * cos - vertexZ[v] * sin) >> 16;
            vertexZ[v] = (vertexY[v] * sin + vertexZ[v] * cos) >> 16;
            vertexY[v] = temp;
        }
    }
    if (rotY == 0) {
        return;
    }
    sin = SIN[rotY];
    cos = COS[rotY];
    for (v = 0; v < vertexCount; v++) {
        temp = (vertexZ[v] * sin + vertexX[v] * cos) >> 16;
        vertexZ[v] = (vertexZ[v] * cos - vertexX[v] * sin) >> 16;
        vertexX[v] = temp;
    }
}

int RawModel::addOrReuseGroundVertex(int x, int z) {
    for (int i = 0; i < vertexCount; i++) {
        if (vertexX[i] == x && vertexY[i] == 0 && vertexZ[i] == z) {
            return i;
        }
    }
    vertexX[vertexCount] = x;
    vertexY[vertexCount] = 0;
    vertexZ[vertexCount] = z;
    return vertexCount++;
}

void RawModel::recolor(int16_t src, int16_t dest) {
    for (int i = 0; i < triangleCount; i++) {
        if (triangleColors[i] == src) {
            triangleColors[i] = dest;
        }
    }
}

void RawModel::decodeOld(jvm::JArray<int8_t> src) {
    bool hasTriangleInfo = false;
    bool hasTextures = false;
    jvm::Ref<Buffer> buffer1 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer2 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer3 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer4 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer5 = jvm::jnew<Buffer>(src);
    buffer1->offset = src.length() - 18;
    int vertexCount = buffer1->g2();
    int triangleCount = buffer1->g2();
    int texturedCount = buffer1->g1();
    int hasInfo = buffer1->g1();
    int hasPriorities = buffer1->g1();
    int hasAlpha = buffer1->g1();
    int hasTriangleBones = buffer1->g1();
    int hasVertexBones = buffer1->g1();
    int dxDataLength = buffer1->g2();
    int dyDataLength = buffer1->g2();
    int dzDataLength = buffer1->g2();
    int vertexIndexDataLength = buffer1->g2();
    int offset = vertexCount;
    int triangleTypeDataOffset = offset;
    offset += triangleCount;
    int trianglePriorityDataOffset = offset;
    if (hasPriorities == 255) {
        offset += triangleCount;
    }
    int triangleBonesDataOffset = offset;
    if (hasTriangleBones == 1) {
        offset += triangleCount;
    }
    int triangleInfoDataOffset = offset;
    if (hasInfo == 1) {
        offset += triangleCount;
    }
    int vertexBonesOffset = offset;
    if (hasVertexBones == 1) {
        offset += vertexCount;
    }
    int triangleAlphaDataOffset = offset;
    if (hasAlpha == 1) {
        offset += triangleCount;
    }
    int vertexIndexDataOffset = offset;
    offset += vertexIndexDataLength;
    int triangleColorDataOffset = offset;
    offset += triangleCount * 2;
    int pmnDataOffset = offset;
    offset += texturedCount * 6;
    int dxDataOffset = offset;
    offset += dxDataLength;
    int dyDataOffset = offset;
    offset += dyDataLength;
    int dzDataOffset = offset;
    this->vertexCount = vertexCount;
    this->triangleCount = triangleCount;
    this->texturedCount = texturedCount;
    vertexX = jvm::JArray<int>(vertexCount);
    vertexY = jvm::JArray<int>(vertexCount);
    vertexZ = jvm::JArray<int>(vertexCount);
    triangleVertexA = jvm::JArray<int>(triangleCount);
    triangleVertexB = jvm::JArray<int>(triangleCount);
    triangleVertexC = jvm::JArray<int>(triangleCount);
    if (texturedCount > 0) {
        textureTypes = jvm::JArray<int8_t>(texturedCount);
        textureFacesP = jvm::JArray<int16_t>(texturedCount);
        textureFacesM = jvm::JArray<int16_t>(texturedCount);
        textureFacesN = jvm::JArray<int16_t>(texturedCount);
    }
    if (hasVertexBones == 1) {
        vertexBones = jvm::JArray<int>(vertexCount);
    }
    if (hasInfo == 1) {
        triangleInfo = jvm::JArray<int8_t>(triangleCount);
        triangleTextureIndex = jvm::JArray<int8_t>(triangleCount);
        triangleTextures = jvm::JArray<int16_t>(triangleCount);
    }
    if (hasPriorities == 255) {
        trianglePriorities = jvm::JArray<int8_t>(triangleCount);
    } else {
        priority = (int8_t)hasPriorities;
    }
    if (hasAlpha == 1) {
        triangleAlpha = jvm::JArray<int8_t>(triangleCount);
    }
    if (hasTriangleBones == 1) {
        triangleBones = jvm::JArray<int>(triangleCount);
    }
    triangleColors = jvm::JArray<int16_t>(triangleCount);
    buffer1->offset = 0;
    buffer2->offset = dxDataOffset;
    buffer3->offset = dyDataOffset;
    buffer4->offset = dzDataOffset;
    buffer5->offset = vertexBonesOffset;
    int prevVertexX = 0;
    int prevVertexY = 0;
    int prevVertexZ = 0;
    for (int v = 0; v < vertexCount; v++) {
        int flags = buffer1->g1();
        int dx = 0;
        if ((flags & 0x1) != 0) {
            dx = buffer2->gsmart();
        }
        int dy = 0;
        if ((flags & 0x2) != 0) {
            dy = buffer3->gsmart();
        }
        int dz = 0;
        if ((flags & 0x4) != 0) {
            dz = buffer4->gsmart();
        }
        vertexX[v] = prevVertexX + dx;
        vertexY[v] = prevVertexY + dy;
        vertexZ[v] = prevVertexZ + dz;
        prevVertexX = vertexX[v];
        prevVertexY = vertexY[v];
        prevVertexZ = vertexZ[v];
        if (hasVertexBones == 1) {
            vertexBones[v] = buffer5->g1();
        }
    }
    buffer1->offset = triangleColorDataOffset;
    buffer2->offset = triangleInfoDataOffset;
    buffer3->offset = trianglePriorityDataOffset;
    buffer4->offset = triangleAlphaDataOffset;
    buffer5->offset = triangleBonesDataOffset;
    for (int t = 0; t < triangleCount; t++) {
        triangleColors[t] = (int16_t)buffer1->g2();
        if (hasInfo == 1) {
            int flags = buffer2->g1();
            if ((flags & 0x1) == 1) {
                triangleInfo[t] = (int8_t)1;
                hasTriangleInfo = true;
            } else {
                triangleInfo[t] = (int8_t)0;
            }
            if ((flags & 0x2) == 2) {
                triangleTextureIndex[t] = (int8_t)(flags >> 2);
                triangleTextures[t] = triangleColors[t];
                triangleColors[t] = (int16_t)127;
                if (triangleTextures[t] != -1) {
                    hasTextures = true;
                }
            } else {
                triangleTextureIndex[t] = (int8_t)-1;
                triangleTextures[t] = (int16_t)-1;
            }
        }
        if (hasPriorities == 255) {
            trianglePriorities[t] = buffer3->g1b();
        }
        if (hasAlpha == 1) {
            triangleAlpha[t] = buffer4->g1b();
        }
        if (hasTriangleBones == 1) {
            triangleBones[t] = buffer5->g1();
        }
    }
    buffer1->offset = vertexIndexDataOffset;
    buffer2->offset = triangleTypeDataOffset;
    int a = 0;
    int b = 0;
    int c = 0;
    int last = 0;
    for (int t = 0; t < triangleCount; t++) {
        int type = buffer2->g1();
        if (type == 1) {
            a = buffer1->gsmart() + last;
            b = buffer1->gsmart() + a;
            c = buffer1->gsmart() + b;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b;
            triangleVertexC[t] = c;
        } else if (type == 2) {
            b = c;
            c = buffer1->gsmart() + last;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b;
            triangleVertexC[t] = c;
        } else if (type == 3) {
            a = c;
            c = buffer1->gsmart() + last;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b;
            triangleVertexC[t] = c;
        } else if (type == 4) {
            int b0 = a;
            a = b;
            b = b0;
            c = buffer1->gsmart() + last;
            last = c;
            triangleVertexA[t] = a;
            triangleVertexB[t] = b0;
            triangleVertexC[t] = c;
        }
    }
    buffer1->offset = pmnDataOffset;
    for (int t = 0; t < texturedCount; t++) {
        textureTypes[t] = (int8_t)0;
        textureFacesP[t] = (int16_t)buffer1->g2();
        textureFacesM[t] = (int16_t)buffer1->g2();
        textureFacesN[t] = (int16_t)buffer1->g2();
    }
    if (triangleTextureIndex != nullptr) {
        bool hasFaceTextures = false;
        for (int i = 0; i < triangleCount; i++) {
            int index = triangleTextureIndex[i] & 0xFF;
            if (index != 255) {
                if ((textureFacesP[index] & 0xFFFF) == triangleVertexA[i] && (textureFacesM[index] & 0xFFFF) == triangleVertexB[i] && (textureFacesN[index] & 0xFFFF) == triangleVertexC[i]) {
                    triangleTextureIndex[i] = (int8_t)-1;
                } else {
                    hasFaceTextures = true;
                }
            }
        }
        if (!hasFaceTextures) {
            triangleTextureIndex = nullptr;
        }
    }
    if (!hasTextures) {
        triangleTextures = nullptr;
    }
    if (!hasTriangleInfo) {
        triangleInfo = nullptr;
    }
}

void RawModel::rotateCounterClockwiseXY() {
    for (int v = 0; v < vertexCount; v++) {
        int temp = vertexZ[v];
        vertexZ[v] = vertexX[v];
        vertexX[v] = -temp;
    }
    invalidate();
}

// static initializers, in Java's textual order
void RawModel::clinit() {
    SIN = MathUtils::sin;
    COS = MathUtils::cos;
    mergedVertexTagsA = jvm::JArray<int>(10000);
    mergedVertexTagsB = jvm::JArray<int>(10000);
}

} // namespace rt4
