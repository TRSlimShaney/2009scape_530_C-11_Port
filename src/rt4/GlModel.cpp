#include "rt4/GlModel.h"

#include <cmath>

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/ColorUtils.h"
#include "rt4/Entity.h"
#include "rt4/FogManager.h"
#include "rt4/GlBoundingBox.h"
#include "rt4/GlBuffer.h"
#include "rt4/GlModelRecoloring.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlVertexBufferObject.h"
#include "rt4/GlobalConfig.h"
#include "rt4/IndexedSprite.h"
#include "rt4/MaterialManager.h"
#include "rt4/MathUtils.h"
#include "rt4/MiniMenu.h"
#include "rt4/Model.h"
#include "rt4/ParticleSystem.h"
#include "rt4/Preferences.h"
#include "rt4/Rasteriser.h"
#include "rt4/RawModel.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/TextureProvider.h"
#include "rt4/TriangleNormal.h"
#include "rt4/VertexNormal.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

bool GlModel::arbVboSupported;
jvm::Ref<Buffer> GlModel::tempBuffer;
jvm::Ref<GlModel> GlModel::entityCopyScratch;
jvm::Ref<GlModel> GlModel::entityCopyTarget;
jvm::Ref<GlModel> GlModel::animCopyScratch;
jvm::Ref<GlModel> GlModel::animCopyTarget;
jvm::Ref<GlModel> GlModel::locCopyScratch;
jvm::Ref<GlModel> GlModel::locCopyTarget;
jvm::JArray<int> GlModel::pickVertexScreenY;
jvm::JArray<int> GlModel::pickVertexScreenX;
bool GlModel::originValid = false;
float GlModel::sphericalU;
jvm::JArray<int64_t> GlModel::aLongArray10;
jvm::Ref<jext::java_nio_ByteBuffer> GlModel::aByteBuffer9;
float GlModel::planarV;
int GlModel::originX;
float GlModel::sphericalV;
int GlModel::originZ;
float GlModel::cylindricalU;
float GlModel::planarU;
int GlModel::originY;
float GlModel::cylindricalV;
int GlModel::pickScreenX = 0;

GlModel::GlModel() {
}

GlModel::GlModel(jvm::Ref<RawModel> model, int ambience, int contrast, bool sortByPriority) {
    jvm::JArray<int> triOrder = jvm::JArray<int>(model->triangleCount);
    vertexOffsets = jvm::JArray<int>(model->vertexCount + 1);
    for (int i = 0; i < model->triangleCount; i++) {
        if (((model->triangleInfo == nullptr) || (model->triangleInfo[i] != 2)) && ((model->triangleTextures == nullptr) || (model->triangleTextures[i] == -1) || !Rasteriser::textureProvider->isTextureFlipped(model->triangleTextures[i] & 0xFFFF))) {
            triOrder[triangleCount++] = i;
            vertexOffsets[model->triangleVertexA[i]]++;
            vertexOffsets[model->triangleVertexB[i]]++;
            vertexOffsets[model->triangleVertexC[i]]++;
        }
    }
    jvm::JArray<int64_t> sortKeys = jvm::JArray<int64_t>(triangleCount);
    int j = 0;
    int k = 0;
    int sortKey = 0;
    int offset = 0;
    for (j = 0; j < triangleCount; j++) {
        k = triOrder[j];
        sortKey = 0;
        int8_t texGroup = (int8_t)0;
        int materialType = 0;
        int animationType = 0;
        int16_t texture = (int16_t)-1;
        if (model->triangleTextures != nullptr) {
            texture = model->triangleTextures[k];
            if (texture != -1) {
                materialType = Rasteriser::textureProvider->getMaterialType(texture & 0xFFFF);
                animationType = Rasteriser::textureProvider->getAnimationType(texture & 0xFFFF);
            }
        }
        bool hasTransparency = (model->triangleAlpha != nullptr && model->triangleAlpha[k] != 0) || (texture != -1 && !Rasteriser::textureProvider->isOpaque(texture & 0xFFFF));
        if ((sortByPriority || hasTransparency) && model->trianglePriorities != nullptr) {
            sortKey += model->trianglePriorities[k] << 17;
        }
        if (hasTransparency) {
            sortKey += 65536;
        }
        sortKey += (materialType & 0xFF) << 8;
        sortKey += animationType & 0xFF;
        offset = texGroup + ((texture & 0xFFFF) << 16);
        int packedIdx = offset + (j & 0xFFFF);
        sortKeys[j] = ((int64_t)sortKey << 32) + (int64_t)packedIdx;
    }
    ArrayUtils::sort(sortKeys, triOrder);
    vertexCount = model->vertexCount;
    vertexX = model->vertexX;
    vertexY = model->vertexY;
    vertexZ = model->vertexZ;
    vertexBones = model->vertexBones;
    vertexSources = model->vertexSources;
    j = triangleCount * 3;
    this->normalX = jvm::JArray<int16_t>(j);
    this->normalY = jvm::JArray<int16_t>(j);
    this->normalZ = jvm::JArray<int16_t>(j);
    normalMagnitude = jvm::JArray<int16_t>(j);
    vertexS = jvm::JArray<float>(j);
    vertexT = jvm::JArray<float>(j);
    triangleColors = jvm::JArray<int16_t>(triangleCount);
    triangleAlpha = jvm::JArray<int8_t>(triangleCount);
    triangleVertexA = jvm::JArray<int16_t>(triangleCount);
    triangleVertexB = jvm::JArray<int16_t>(triangleCount);
    triangleVertexC = jvm::JArray<int16_t>(triangleCount);
    triangleTextures = jvm::JArray<int16_t>(triangleCount);
    if (model->triangleBones != nullptr) {
        triangleBones = jvm::JArray<int8_t>(triangleCount);
    }
    if (model->triangleSources != nullptr) {
        triangleSources = jvm::JArray<int16_t>(triangleCount);
    }
    bounds = jvm::jnew<GlBoundingBox>();
    vertexBuffer = jvm::jnew<GlBuffer>();
    colorBuffer = jvm::jnew<GlBuffer>();
    if (Preferences::highDetailLighting) {
        normalsBuffer = jvm::jnew<GlBuffer>();
    }
    texCoordBuffer = jvm::jnew<GlBuffer>();
    indexBuffer = jvm::jnew<GlBuffer>();
    ambient = (int16_t)ambience;
    this->contrast = (int16_t)contrast;
    vertexLookup = jvm::JArray<int16_t>(j);
    aLongArray10 = jvm::JArray<int64_t>(j);
    k = 0;
    for (sortKey = 0; sortKey < model->vertexCount; sortKey++) {
        offset = vertexOffsets[sortKey];
        vertexOffsets[sortKey] = k;
        k += offset;
    }
    vertexOffsets[model->vertexCount] = k;
    jvm::JArray<int> centerX = nullptr;
    jvm::JArray<int> centerY = nullptr;
    jvm::JArray<int> centerZ = nullptr;
    jvm::JArray<jvm::JArray<float> > matrices = nullptr;
    int vz = 0;
    int n = 0;
    float scaleU = 0;
    float scaleW = 0;
    float scaleV = 0;
    if (model->triangleTextureIndex != nullptr) {
        n = model->texturedCount;
        jvm::JArray<int> minBoundsX = jvm::JArray<int>(n);
        jvm::JArray<int> maxBoundsX = jvm::JArray<int>(n);
        jvm::JArray<int> minBoundsY = jvm::JArray<int>(n);
        jvm::JArray<int> maxBoundsY = jvm::JArray<int>(n);
        jvm::JArray<int> minBoundsZ = jvm::JArray<int>(n);
        jvm::JArray<int> maxBoundsZ = jvm::JArray<int>(n);
        int m = 0;
        for (m = 0; m < n; m++) {
            minBoundsX[m] = 2147483647;
            maxBoundsX[m] = -2147483647;
            minBoundsY[m] = 2147483647;
            maxBoundsY[m] = -2147483647;
            minBoundsZ[m] = 2147483647;
            maxBoundsZ[m] = -2147483647;
        }
        for (m = 0; m < triangleCount; m++) {
            int origTriIdx = triOrder[m];
            if (model->triangleTextureIndex[origTriIdx] != -1) {
                int texGroupIdx = model->triangleTextureIndex[origTriIdx] & 0xFF;
                for (int v = 0; v < 3; v++) {
                    int vertIdx = 0;
                    if (v == 0) {
                        vertIdx = model->triangleVertexA[origTriIdx];
                    } else if (v == 1) {
                        vertIdx = model->triangleVertexB[origTriIdx];
                    } else {
                        vertIdx = model->triangleVertexC[origTriIdx];
                    }
                    int vx = model->vertexX[vertIdx];
                    int vy = model->vertexY[vertIdx];
                    vz = model->vertexZ[vertIdx];
                    if (vx < minBoundsX[texGroupIdx]) {
                        minBoundsX[texGroupIdx] = vx;
                    }
                    if (vx > maxBoundsX[texGroupIdx]) {
                        maxBoundsX[texGroupIdx] = vx;
                    }
                    if (vy < minBoundsY[texGroupIdx]) {
                        minBoundsY[texGroupIdx] = vy;
                    }
                    if (vy > maxBoundsY[texGroupIdx]) {
                        maxBoundsY[texGroupIdx] = vy;
                    }
                    if (vz < minBoundsZ[texGroupIdx]) {
                        minBoundsZ[texGroupIdx] = vz;
                    }
                    if (vz > maxBoundsZ[texGroupIdx]) {
                        maxBoundsZ[texGroupIdx] = vz;
                    }
                }
            }
        }
        centerX = jvm::JArray<int>(n);
        centerY = jvm::JArray<int>(n);
        centerZ = jvm::JArray<int>(n);
        matrices = jvm::JArray<jvm::JArray<float> >(n);
        for (m = 0; m < n; m++) {
            int8_t textureType = model->textureTypes[m];
            if (textureType > 0) {
                centerX[m] = (minBoundsX[m] + maxBoundsX[m]) / 2;
                centerY[m] = (minBoundsY[m] + maxBoundsY[m]) / 2;
                centerZ[m] = (minBoundsZ[m] + maxBoundsZ[m]) / 2;
                if (textureType == 1) {
                    int16_t scaleXRaw = model->texturesScaleX[m];
                    if (scaleXRaw == 0) {
                        scaleU = 1.0f;
                        scaleV = 1.0f;
                    } else if (scaleXRaw > 0) {
                        scaleU = 1.0f;
                        scaleV = (float)scaleXRaw / 1024.0f;
                    } else {
                        scaleV = 1.0f;
                        scaleU = (float)(-scaleXRaw) / 1024.0f;
                    }
                    scaleW = 64.0f / (float)(model->texturesScaleY[m] & 0xFFFF);
                } else if (textureType == 2) {
                    scaleU = 64.0f / (float)(model->texturesScaleX[m] & 0xFFFF);
                    scaleW = 64.0f / (float)(model->texturesScaleY[m] & 0xFFFF);
                    scaleV = 64.0f / (float)(model->texturesScaleZ[m] & 0xFFFF);
                } else {
                    scaleU = (float)model->texturesScaleX[m] / 1024.0f;
                    scaleW = (float)model->texturesScaleY[m] / 1024.0f;
                    scaleV = (float)model->texturesScaleZ[m] / 1024.0f;
                }
                matrices[m] = buildTextureTransformMatrix((int)model->textureFacesP[m], (int)model->textureFacesM[m], (int)model->textureFacesN[m], model->textureRotationY[m] & 0xFF, scaleU, scaleW, scaleV);
            }
        }
    }
    int color = 0;
    int16_t tex = 0;
    for (n = 0; n < triangleCount; n++) {
        int origIdx = triOrder[n];
        color = model->triangleColors[origIdx] & 0xFFFF;
        if (model->triangleTextures == nullptr) {
            tex = (int16_t)-1;
        } else {
            tex = model->triangleTextures[origIdx];
        }
        int texIdx = 0;
        if (model->triangleTextureIndex == nullptr) {
            texIdx = -1;
        } else {
            texIdx = (int)model->triangleTextureIndex[origIdx];
        }
        int alpha = 0;
        if (model->triangleAlpha == nullptr) {
            alpha = 0;
        } else {
            alpha = model->triangleAlpha[origIdx] & 0xFF;
        }
        float uA = 0.0f;
        float vA = 0.0f;
        float uB = 0.0f;
        scaleU = 0.0f;
        scaleW = 0.0f;
        scaleV = 0.0f;
        int8_t wrapB = (int8_t)0;
        int8_t wrapC = (int8_t)0;
        vz = 0;
        int8_t texType = 0;
        int vertC = 0;
        int cy = 0;
        if (tex != -1) {
            if (texIdx == -1) {
                uA = 0.0f;
                vA = 1.0f;
                uB = 1.0f;
                scaleU = 1.0f;
                wrapB = (int8_t)1;
                scaleW = 0.0f;
                scaleV = 0.0f;
                wrapC = (int8_t)2;
            } else {
                texIdx &= 0xFF;
                texType = model->textureTypes[texIdx];
                int vertA = 0;
                int vertB = 0;
                float pz = 0;
                float edgeAx = 0;
                float edgeAy = 0;
                float dBz = 0;
                float dCx = 0;
                float dCy = 0;
                float dCz = 0;
                float crossX = 0;
                float crossY = 0;
                if (texType == 0) {
                    vertA = model->triangleVertexA[origIdx];
                    vertB = model->triangleVertexB[origIdx];
                    vertC = model->triangleVertexC[origIdx];
                    int16_t faceP = model->textureFacesP[texIdx];
                    int16_t faceM = model->textureFacesM[texIdx];
                    int16_t faceN = model->textureFacesN[texIdx];
                    float px = (float)model->vertexX[faceP];
                    float py = (float)model->vertexY[faceP];
                    pz = (float)model->vertexZ[faceP];
                    edgeAx = (float)model->vertexX[faceM] - px;
                    edgeAy = (float)model->vertexY[faceM] - py;
                    float edgeAz = (float)model->vertexZ[faceM] - pz;
                    float edgeBx = (float)model->vertexX[faceN] - px;
                    float edgeBy = (float)model->vertexY[faceN] - py;
                    float edgeBz = (float)model->vertexZ[faceN] - pz;
                    float dAx = (float)model->vertexX[vertA] - px;
                    float dAy = (float)model->vertexY[vertA] - py;
                    float dAz = (float)model->vertexZ[vertA] - pz;
                    float dBx = (float)model->vertexX[vertB] - px;
                    float dBy = (float)model->vertexY[vertB] - py;
                    dBz = (float)model->vertexZ[vertB] - pz;
                    dCx = (float)model->vertexX[vertC] - px;
                    dCy = (float)model->vertexY[vertC] - py;
                    dCz = (float)model->vertexZ[vertC] - pz;
                    crossX = edgeAy * edgeBz - edgeAz * edgeBy;
                    crossY = edgeAz * edgeBx - edgeAx * edgeBz;
                    float crossZ = edgeAx * edgeBy - edgeAy * edgeBx;
                    float invRowX = edgeBy * crossZ - edgeBz * crossY;
                    float invRowY = edgeBz * crossX - edgeBx * crossZ;
                    float invRowZ = edgeBx * crossY - edgeBy * crossX;
                    float invDet = 1.0f / (invRowX * edgeAx + invRowY * edgeAy + invRowZ * edgeAz);
                    uA = (invRowX * dAx + invRowY * dAy + invRowZ * dAz) * invDet;
                    uB = (invRowX * dBx + invRowY * dBy + invRowZ * dBz) * invDet;
                    scaleW = (invRowX * dCx + invRowY * dCy + invRowZ * dCz) * invDet;
                    float invRow2X = edgeAy * crossZ - edgeAz * crossY;
                    float invRow2Y = edgeAz * crossX - edgeAx * crossZ;
                    float invRow2Z = edgeAx * crossY - edgeAy * crossX;
                    float invDet2 = 1.0f / (invRow2X * edgeBx + invRow2Y * edgeBy + invRow2Z * edgeBz);
                    vA = (invRow2X * dAx + invRow2Y * dAy + invRow2Z * dAz) * invDet2;
                    scaleU = (invRow2X * dBx + invRow2Y * dBy + invRow2Z * dBz) * invDet2;
                    scaleV = (invRow2X * dCx + invRow2Y * dCy + invRow2Z * dCz) * invDet2;
                } else {
                    vertA = model->triangleVertexA[origIdx];
                    vertB = model->triangleVertexB[origIdx];
                    vertC = model->triangleVertexC[origIdx];
                    int cx = centerX[texIdx];
                    cy = centerY[texIdx];
                    int cz = centerZ[texIdx];
                    jvm::JArray<float> matrix = matrices[texIdx];
                    int8_t direction = model->textureDirection[texIdx];
                    pz = (float)model->textureSpeed[texIdx] / 256.0f;
                    if (texType == 1) {
                        edgeAx = (float)(model->texturesScaleZ[texIdx] & 0xFFFF) / 1024.0f;
                        calculateCylindricalUV(model->vertexX[vertA], model->vertexY[vertA], model->vertexZ[vertA], cx, cy, cz, matrix, edgeAx, (int)direction, pz);
                        uA = cylindricalU;
                        vA = cylindricalV;
                        calculateCylindricalUV(model->vertexX[vertB], model->vertexY[vertB], model->vertexZ[vertB], cx, cy, cz, matrix, edgeAx, (int)direction, pz);
                        uB = cylindricalU;
                        scaleU = cylindricalV;
                        calculateCylindricalUV(model->vertexX[vertC], model->vertexY[vertC], model->vertexZ[vertC], cx, cy, cz, matrix, edgeAx, (int)direction, pz);
                        scaleW = cylindricalU;
                        scaleV = cylindricalV;
                        edgeAy = edgeAx / 2.0f;
                        if ((direction & 0x1) == 0) {
                            if (uB - uA > edgeAy) {
                                uB -= edgeAx;
                                wrapB = (int8_t)1;
                            } else if (uA - uB > edgeAy) {
                                uB += edgeAx;
                                wrapB = (int8_t)2;
                            }
                            if (scaleW - uA > edgeAy) {
                                scaleW -= edgeAx;
                                wrapC = (int8_t)1;
                            } else if (uA - scaleW > edgeAy) {
                                scaleW += edgeAx;
                                wrapC = (int8_t)2;
                            }
                        } else {
                            if (scaleU - vA > edgeAy) {
                                scaleU -= edgeAx;
                                wrapB = (int8_t)1;
                            } else if (vA - scaleU > edgeAy) {
                                scaleU += edgeAx;
                                wrapB = (int8_t)2;
                            }
                            if (scaleV - vA > edgeAy) {
                                scaleV -= edgeAx;
                                wrapC = (int8_t)1;
                            } else if (vA - scaleV > edgeAy) {
                                scaleV += edgeAx;
                                wrapC = (int8_t)2;
                            }
                        }
                    } else if (texType == 2) {
                        edgeAx = (float)model->textureTransU[texIdx] / 256.0f;
                        edgeAy = (float)model->textureTransV[texIdx] / 256.0f;
                        int abx = model->vertexX[vertB] - model->vertexX[vertA];
                        int aby = model->vertexY[vertB] - model->vertexY[vertA];
                        int abz = model->vertexZ[vertB] - model->vertexZ[vertA];
                        int acx = model->vertexX[vertC] - model->vertexX[vertA];
                        int acy = model->vertexY[vertC] - model->vertexY[vertA];
                        int acz = model->vertexZ[vertC] - model->vertexZ[vertA];
                        int normalX = aby * acz - acy * abz;
                        int normalY = abz * acx - acz * abx;
                        int normalZ = abx * acy - acx * aby;
                        dBz = 64.0f / (float)(model->texturesScaleX[texIdx] & 0xFFFF);
                        dCx = 64.0f / (float)(model->texturesScaleY[texIdx] & 0xFFFF);
                        dCy = 64.0f / (float)(model->texturesScaleZ[texIdx] & 0xFFFF);
                        dCz = ((float)normalX * matrix[0] + (float)normalY * matrix[1] + (float)normalZ * matrix[2]) / dBz;
                        crossX = ((float)normalX * matrix[3] + (float)normalY * matrix[4] + (float)normalZ * matrix[5]) / dCx;
                        crossY = ((float)normalX * matrix[6] + (float)normalY * matrix[7] + (float)normalZ * matrix[8]) / dCy;
                        vz = getDominantAxis(dCz, crossX, crossY);
                        calculatePlanarUV(model->vertexX[vertA], model->vertexY[vertA], model->vertexZ[vertA], cx, cy, cz, vz, matrix, (int)direction, pz, edgeAx, edgeAy);
                        uA = planarU;
                        vA = planarV;
                        calculatePlanarUV(model->vertexX[vertB], model->vertexY[vertB], model->vertexZ[vertB], cx, cy, cz, vz, matrix, (int)direction, pz, edgeAx, edgeAy);
                        uB = planarU;
                        scaleU = planarV;
                        calculatePlanarUV(model->vertexX[vertC], model->vertexY[vertC], model->vertexZ[vertC], cx, cy, cz, vz, matrix, (int)direction, pz, edgeAx, edgeAy);
                        scaleW = planarU;
                        scaleV = planarV;
                    } else if (texType == 3) {
                        calculateSphericalUV(model->vertexX[vertA], model->vertexY[vertA], model->vertexZ[vertA], cx, cy, cz, matrix, (int)direction, pz);
                        uA = sphericalU;
                        vA = sphericalV;
                        calculateSphericalUV(model->vertexX[vertB], model->vertexY[vertB], model->vertexZ[vertB], cx, cy, cz, matrix, (int)direction, pz);
                        uB = sphericalU;
                        scaleU = sphericalV;
                        calculateSphericalUV(model->vertexX[vertC], model->vertexY[vertC], model->vertexZ[vertC], cx, cy, cz, matrix, (int)direction, pz);
                        scaleW = sphericalU;
                        scaleV = sphericalV;
                        if ((direction & 0x1) == 0) {
                            if (uB - uA > 0.5f) {
                                uB--;
                                wrapB = (int8_t)1;
                            } else if (uA - uB > 0.5f) {
                                uB++;
                                wrapB = (int8_t)2;
                            }
                            if (scaleW - uA > 0.5f) {
                                scaleW--;
                                wrapC = (int8_t)1;
                            } else if (uA - scaleW > 0.5f) {
                                scaleW++;
                                wrapC = (int8_t)2;
                            }
                        } else {
                            if (scaleU - vA > 0.5f) {
                                scaleU--;
                                wrapB = (int8_t)1;
                            } else if (vA - scaleU > 0.5f) {
                                scaleU++;
                                wrapB = (int8_t)2;
                            }
                            if (scaleV - vA > 0.5f) {
                                scaleV--;
                                wrapC = (int8_t)1;
                            } else if (vA - scaleV > 0.5f) {
                                scaleV++;
                                wrapC = (int8_t)2;
                            }
                        }
                    }
                }
            }
        }
        model->calculateNormals();
        if (model->triangleInfo == nullptr) {
            texType = (int8_t)0;
        } else {
            texType = model->triangleInfo[origIdx];
        }
        if (texType == 0) {
            int64_t normalKey = (int64_t)(texIdx << 2) + (((int64_t)(vz << 24) + (int64_t)(color << 8) + (int64_t)alpha) << 32);
            vertC = model->triangleVertexA[origIdx];
            jvm::Ref<VertexNormal> normalA = model->vertexNormals[vertC];
            triangleVertexA[n] = findOrCreateVertex(model, vertC, normalKey, normalA->x, normalA->y, normalA->z, normalA->magnitude, uA, vA);
            cy = model->triangleVertexB[origIdx];
            jvm::Ref<VertexNormal> normalB = model->vertexNormals[cy];
            triangleVertexB[n] = findOrCreateVertex(model, cy, normalKey + (int64_t)wrapB, normalB->x, normalB->y, normalB->z, normalB->magnitude, uB, scaleU);
            int vertIdxC = model->triangleVertexC[origIdx];
            jvm::Ref<VertexNormal> normalC = model->vertexNormals[vertIdxC];
            triangleVertexC[n] = findOrCreateVertex(model, vertIdxC, normalKey + (int64_t)wrapC, normalC->x, normalC->y, normalC->z, normalC->magnitude, scaleW, scaleV);
        } else if (texType == 1) {
            jvm::Ref<TriangleNormal> triNormal = model->triangleNormals[origIdx];
            int64_t flatKey = (int64_t)((texIdx << 2) + (triNormal->x > 0 ? 1024 : 2048) + ((triNormal->y + 256) << 12) + ((triNormal->z + 256) << 22)) + (((int64_t)(vz << 24) + (int64_t)(color << 8) + (int64_t)alpha) << 32);
            triangleVertexA[n] = findOrCreateVertex(model, model->triangleVertexA[origIdx], flatKey, triNormal->x, triNormal->y, triNormal->z, 0, uA, vA);
            triangleVertexB[n] = findOrCreateVertex(model, model->triangleVertexB[origIdx], flatKey + (int64_t)wrapB, triNormal->x, triNormal->y, triNormal->z, 0, uB, scaleU);
            triangleVertexC[n] = findOrCreateVertex(model, model->triangleVertexC[origIdx], flatKey + (int64_t)wrapC, triNormal->x, triNormal->y, triNormal->z, 0, scaleW, scaleV);
        }
        if (model->triangleTextures == nullptr) {
            triangleTextures[n] = (int16_t)-1;
        } else {
            triangleTextures[n] = model->triangleTextures[origIdx];
        }
        if (triangleBones != nullptr) {
            triangleBones[n] = (int8_t)model->triangleBones[origIdx];
        }
        triangleColors[n] = model->triangleColors[origIdx];
        if (model->triangleAlpha != nullptr) {
            triangleAlpha[n] = model->triangleAlpha[origIdx];
        }
        if (model->triangleSources != nullptr) {
            triangleSources[n] = model->triangleSources[origIdx];
        }
    }
    n = 0;
    int16_t lastTexture = (int16_t)-10000;
    for (color = 0; color < triangleCount; color++) {
        tex = triangleTextures[color];
        if (tex != lastTexture) {
            n++;
            lastTexture = tex;
        }
    }
    textureGroupOffsets = jvm::JArray<int>(n + 1);
    n = 0;
    lastTexture = (int16_t)-10000;
    for (color = 0; color < triangleCount; color++) {
        tex = triangleTextures[color];
        if (tex != lastTexture) {
            textureGroupOffsets[n++] = color;
            lastTexture = tex;
        }
    }
    textureGroupOffsets[n] = triangleCount;
    aLongArray10 = nullptr;
    this->normalX = ArrayUtils::copyOf(this->normalX, uniqueVertexCount);
    this->normalY = ArrayUtils::copyOf(this->normalY, uniqueVertexCount);
    this->normalZ = ArrayUtils::copyOf(this->normalZ, uniqueVertexCount);
    normalMagnitude = ArrayUtils::copyOf(normalMagnitude, uniqueVertexCount);
    vertexS = ArrayUtils::copyOf(vertexS, uniqueVertexCount);
    vertexT = ArrayUtils::copyOf(vertexT, uniqueVertexCount);
}

GlModel::~GlModel() {
}

int GlModel::getDominantAxis(float x, float y, float z) {
    float absX = x < 0.0f ? -x : x;
    float absY = y < 0.0f ? -y : y;
    float absZ = z < 0.0f ? -z : z;
    if (absY > absX && absY > absZ) {
        return y > 0.0f ? 0 : 1;
    } else if (absZ > absX && absZ > absY) {
        return z > 0.0f ? 2 : 3;
    } else if (x > 0.0f) {
        return 4;
    } else {
        return 5;
    }
}

void GlModel::calculateCylindricalUV(int vx, int vy, int vz, int cx, int cy, int cz, jvm::JArray<float> matrix, float scale, int direction, float speed) {
    int dx = vx - cx;
    int dy = vy - cy;
    int dz = vz - cz;
    float tx = (float)dx * matrix[0] + (float)dy * matrix[1] + (float)dz * matrix[2];
    float ty = (float)dx * matrix[3] + (float)dy * matrix[4] + (float)dz * matrix[5];
    float tz = (float)dx * matrix[6] + (float)dy * matrix[7] + (float)dz * matrix[8];
    float u = (float)std::atan2((double)tx, (double)tz) / 6.2831855f + 0.5f;
    if (scale != 1.0f) {
        u *= scale;
    }
    float v = ty + speed + 0.5f;
    float temp = 0;
    if (direction == 1) {
        temp = u;
        u = -v;
        v = temp;
    } else if (direction == 2) {
        u = -u;
        v = -v;
    } else if (direction == 3) {
        temp = u;
        u = v;
        v = -temp;
    }
    cylindricalU = u;
    cylindricalV = v;
}

int GlModel::packColorToRGBA(int color, int16_t texture, int lightness, int8_t alpha) {
    int rgb = Rasteriser::palette[ColorUtils::multiplyLightness2(color, lightness)];
    if (texture != -1) {
        int brightness = Rasteriser::textureProvider->getTextureBrightness(texture & 0xFFFF);
        int white = 0;
        int blended = 0;
        if (brightness != 0) {
            if (lightness < 0) {
                white = 0;
            } else if (lightness > 127) {
                white = 16777215;
            } else {
                white = lightness * 131586;
            }
            if (brightness == 256) {
                rgb = white;
            } else {
                blended = 256 - brightness;
                rgb = ((((white & 0xFF00FF) * brightness + (rgb & 0xFF00FF) * blended) & -16711936) + (((white & 0xFF00) * brightness + (rgb & 0xFF00) * blended) & 0xFF0000)) >> 8;
            }
        }
        white = Rasteriser::textureProvider->getTextureSpeed(texture & 0xFFFF);
        if (white != 0) {
            white += 256;
            int red = ((rgb >> 16) & 0xFF) * white;
            if (red > 65535) {
                red = 65535;
            }
            blended = ((rgb >> 8) & 0xFF) * white;
            if (blended > 65535) {
                blended = 65535;
            }
            int blue = (rgb & 0xFF) * white;
            if (blue > 65535) {
                blue = 65535;
            }
            rgb = ((red & 0xFF00) << 8) + (blended & 0xFF00) + (blue >> 8);
        }
    }
    return (rgb << 8) + (255 - (alpha & 0xFF));
}

jvm::JArray<float> GlModel::buildTextureTransformMatrix(int faceP, int faceM, int faceN, int rotation, float scaleX, float scaleY, float scaleZ) {
    jvm::JArray<float> yawMatrix = jvm::JArray<float>(9);
    jvm::JArray<float> result = jvm::JArray<float>(9);
    float cos = (float)std::cos((double)((float)rotation * 0.024543693f));
    float sin = (float)std::sin((double)((float)rotation * 0.024543693f));
    yawMatrix[0] = cos;
    yawMatrix[1] = 0.0f;
    yawMatrix[2] = sin;
    yawMatrix[3] = 0.0f;
    yawMatrix[4] = 1.0f;
    yawMatrix[5] = 0.0f;
    yawMatrix[6] = -sin;
    yawMatrix[7] = 0.0f;
    yawMatrix[8] = cos;
    jvm::JArray<float> tiltMatrix = jvm::JArray<float>(9);
    float nz = 1.0f;
    float nx = 0.0f;
    float ny = (float)faceM / 32767.0f;
    float sinTilt = -((float)std::sqrt((double)(1.0f - ny * ny)));
    float oneMinusCos = 1.0f - ny;
    float magnitude = (float)std::sqrt((double)(faceP * faceP + faceN * faceN));
    if (magnitude == 0.0f && ny == 0.0f) {
        result = yawMatrix;
    } else {
        if (magnitude != 0.0f) {
            nz = (float)(-faceN) / magnitude;
            nx = (float)faceP / magnitude;
        }
        tiltMatrix[0] = ny + nz * nz * oneMinusCos;
        tiltMatrix[1] = nx * sinTilt;
        tiltMatrix[2] = nx * nz * oneMinusCos;
        tiltMatrix[3] = -nx * sinTilt;
        tiltMatrix[4] = ny;
        tiltMatrix[5] = nz * sinTilt;
        tiltMatrix[6] = nz * nx * oneMinusCos;
        tiltMatrix[7] = -nz * sinTilt;
        tiltMatrix[8] = ny + nx * nx * oneMinusCos;
        result[0] = yawMatrix[0] * tiltMatrix[0] + yawMatrix[1] * tiltMatrix[3] + yawMatrix[2] * tiltMatrix[6];
        result[1] = yawMatrix[0] * tiltMatrix[1] + yawMatrix[1] * tiltMatrix[4] + yawMatrix[2] * tiltMatrix[7];
        result[2] = yawMatrix[0] * tiltMatrix[2] + yawMatrix[1] * tiltMatrix[5] + yawMatrix[2] * tiltMatrix[8];
        result[3] = yawMatrix[3] * tiltMatrix[0] + yawMatrix[4] * tiltMatrix[3] + yawMatrix[5] * tiltMatrix[6];
        result[4] = yawMatrix[3] * tiltMatrix[1] + yawMatrix[4] * tiltMatrix[4] + yawMatrix[5] * tiltMatrix[7];
        result[5] = yawMatrix[3] * tiltMatrix[2] + yawMatrix[4] * tiltMatrix[5] + yawMatrix[5] * tiltMatrix[8];
        result[6] = yawMatrix[6] * tiltMatrix[0] + yawMatrix[7] * tiltMatrix[3] + yawMatrix[8] * tiltMatrix[6];
        result[7] = yawMatrix[6] * tiltMatrix[1] + yawMatrix[7] * tiltMatrix[4] + yawMatrix[8] * tiltMatrix[7];
        result[8] = yawMatrix[6] * tiltMatrix[2] + yawMatrix[7] * tiltMatrix[5] + yawMatrix[8] * tiltMatrix[8];
    }
    result[0] *= scaleX;
    result[1] *= scaleX;
    result[2] *= scaleX;
    result[3] *= scaleY;
    result[4] *= scaleY;
    result[5] *= scaleY;
    result[6] *= scaleZ;
    result[7] *= scaleZ;
    result[8] *= scaleZ;
    return result;
}

void GlModel::calculateSphericalUV(int vx, int vy, int vz, int cx, int cy, int cz, jvm::JArray<float> matrix, int direction, float speed) {
    int dx = vx - cx;
    int dy = vy - cy;
    int dz = vz - cz;
    float tx = (float)dx * matrix[0] + (float)dy * matrix[1] + (float)dz * matrix[2];
    float ty = (float)dx * matrix[3] + (float)dy * matrix[4] + (float)dz * matrix[5];
    float tz = (float)dx * matrix[6] + (float)dy * matrix[7] + (float)dz * matrix[8];
    float magnitude = (float)std::sqrt((double)(tx * tx + ty * ty + tz * tz));
    float u = (float)std::atan2((double)tx, (double)tz) / 6.2831855f + 0.5f;
    float v = (float)std::asin((double)(ty / magnitude)) / 3.1415927f + speed + 0.5f;
    float temp = 0;
    if (direction == 1) {
        temp = u;
        u = -v;
        v = temp;
    } else if (direction == 2) {
        u = -u;
        v = -v;
    } else if (direction == 3) {
        temp = u;
        u = v;
        v = -temp;
    }
    sphericalU = u;
    sphericalV = v;
}

void GlModel::calculatePlanarUV(int vx, int vy, int vz, int cx, int cy, int cz, int axis, jvm::JArray<float> matrix, int direction, float speed, float transU, float transV) {
    int dx = vx - cx;
    int dy = vy - cy;
    int dz = vz - cz;
    float tx = (float)dx * matrix[0] + (float)dy * matrix[1] + (float)dz * matrix[2];
    float ty = (float)dx * matrix[3] + (float)dy * matrix[4] + (float)dz * matrix[5];
    float tz = (float)dx * matrix[6] + (float)dy * matrix[7] + (float)dz * matrix[8];
    float u = 0;
    float v = 0;
    if (axis == 0) {
        u = tx + speed + 0.5f;
        v = transV + 0.5f - tz;
    } else if (axis == 1) {
        u = tx + speed + 0.5f;
        v = tz + transV + 0.5f;
    } else if (axis == 2) {
        u = speed + 0.5f - tx;
        v = transU + 0.5f - ty;
    } else if (axis == 3) {
        u = tx + speed + 0.5f;
        v = transU + 0.5f - ty;
    } else if (axis == 4) {
        u = tz + transV + 0.5f;
        v = transU + 0.5f - ty;
    } else {
        u = transV + 0.5f - tz;
        v = transU + 0.5f - ty;
    }
    float temp = 0;
    if (direction == 1) {
        temp = u;
        u = -v;
        v = temp;
    } else if (direction == 2) {
        u = -u;
        v = -v;
    } else if (direction == 3) {
        temp = u;
        u = v;
        v = -temp;
    }
    planarU = u;
    planarV = v;
}

void GlModel::initCopyTargets() {
    entityCopyScratch = jvm::jnew<GlModel>();
    entityCopyTarget = jvm::jnew<GlModel>();
    animCopyScratch = jvm::jnew<GlModel>();
    animCopyTarget = jvm::jnew<GlModel>();
    locCopyScratch = jvm::jnew<GlModel>();
    locCopyTarget = jvm::jnew<GlModel>();
}

jvm::Ref<Model> GlModel::copyForAnimation(bool shareAlpha, bool shareColors, bool shareNormals) {
    return copyToTarget(shareAlpha, shareColors, shareNormals, animCopyTarget, animCopyScratch);
}

void GlModel::render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneY, int sceneZ, int64_t key, int plane, jvm::Ref<ParticleSystem> particleSystem) {
    if (uniqueVertexCount == 0) {
        return;
    }
    if (!bounds->valid) {
        calculateBounds();
    }
    int16_t cylinderRadius = bounds->cylinderRadius;
    int16_t minY = bounds->minY;
    int16_t maxY = bounds->maxY;
    int rotatedZ = (sceneZ * cosCameraYaw - sceneX * sinCameraYaw) >> 16;
    int projectedDepth = (sceneY * sinCameraPitch + rotatedZ * cosCameraPitch) >> 16;
    int nearClip = projectedDepth + ((cylinderRadius * cosCameraPitch + maxY * sinCameraPitch) >> 16);
    if (nearClip <= 50) {
        return;
    }
    int farClip = projectedDepth + ((-cylinderRadius * cosCameraPitch + minY * sinCameraPitch) >> 16);
    if (farClip >= GlobalConfig::VIEW_DISTANCE) {
        return;
    }
    int projectedX = (sceneZ * sinCameraYaw + sceneX * cosCameraYaw) >> 16;
    int rightEdge = (projectedX + cylinderRadius) << 9;
    if (jvm::idiv(rightEdge, nearClip) <= Rasteriser::screenLowerX) {
        return;
    }
    int leftEdge = (projectedX - cylinderRadius) << 9;
    if (jvm::idiv(leftEdge, nearClip) >= Rasteriser::screenUpperX) {
        return;
    }
    int projectedY = (sceneY * cosCameraPitch - rotatedZ * sinCameraPitch) >> 16;
    int topEdge = (projectedY + ((cylinderRadius * sinCameraPitch + maxY * cosCameraPitch) >> 16)) << 9;
    if (jvm::idiv(topEdge, nearClip) <= Rasteriser::screenLowerY) {
        return;
    }
    int bottomEdge = (projectedY + ((-cylinderRadius * sinCameraPitch + minY * cosCameraPitch) >> 16)) << 9;
    if (jvm::idiv(bottomEdge, nearClip) >= Rasteriser::screenUpperY) {
        return;
    }
    int sinYaw = 0;
    int cosYaw = 0;
    if (yaw != 0) {
        sinYaw = MathUtils::sin[yaw];
        cosYaw = MathUtils::cos[yaw];
    }
    bool roofVisibilityLocPick = false;
    bool miniMenuPick = key > INT64_C(0);
    if ((miniMenuPick || roofVisibilityLocPick) && RawModel::allowInput && farClip > 0) {
        int minScreenX = 0;
        int maxScreenX = 0;
        if (projectedX > 0) {
            minScreenX = jvm::idiv(leftEdge, nearClip);
            maxScreenX = jvm::idiv(rightEdge, farClip);
        } else {
            minScreenX = jvm::idiv(leftEdge, farClip);
            maxScreenX = jvm::idiv(rightEdge, nearClip);
        }
        int minScreenY = 0;
        int maxScreenY = 0;
        if (projectedY > 0) {
            minScreenY = jvm::idiv(bottomEdge, nearClip);
            maxScreenY = jvm::idiv(topEdge, farClip);
        } else {
            minScreenY = jvm::idiv(bottomEdge, farClip);
            maxScreenY = jvm::idiv(topEdge, nearClip);
        }
        if (pickScreenX >= minScreenX && GlModel::pickScreenX <= maxScreenX && RawModel::pickScreenY >= minScreenY && RawModel::pickScreenY <= maxScreenY) {
            minScreenX = 999999;
            maxScreenX = -999999;
            minScreenY = 999999;
            maxScreenY = -999999;
            int16_t boundsMinX = bounds->minX;
            int16_t boundsMaxX = bounds->maxX;
            int16_t boundsMinZ = bounds->minZ;
            int16_t boundsMaxZ = bounds->maxZ;
            jvm::JArray<int> cornersX = jvm::JArray<int>{(int)boundsMinX, (int)boundsMaxX, (int)boundsMinX, (int)boundsMaxX, (int)boundsMinX, (int)boundsMaxX, (int)boundsMinX, (int)boundsMaxX};
            jvm::JArray<int> cornersZ = jvm::JArray<int>{(int)boundsMinZ, (int)boundsMinZ, (int)boundsMaxZ, (int)boundsMaxZ, (int)boundsMinZ, (int)boundsMinZ, (int)boundsMaxZ, (int)boundsMaxZ};
            jvm::JArray<int> cornersY = jvm::JArray<int>{(int)minY, (int)minY, (int)minY, (int)minY, (int)maxY, (int)maxY, (int)maxY, (int)maxY};
            int ci = 0;
            int cx = 0;
            int cy = 0;
            int cz = 0;
            int temp = 0;
            int screenX = 0;
            int screenY = 0;
            for (ci = 0; ci < 8; ci++) {
                cx = cornersX[ci];
                cy = cornersY[ci];
                cz = cornersZ[ci];
                if (yaw != 0) {
                    temp = (cz * sinYaw + cx * cosYaw) >> 16;
                    cz = (cz * cosYaw - cx * sinYaw) >> 16;
                    cx = temp;
                }
                cx += sceneX;
                cy += sceneY;
                cz += sceneZ;
                temp = (cz * sinCameraYaw + cx * cosCameraYaw) >> 16;
                cz = (cz * cosCameraYaw - cx * sinCameraYaw) >> 16;
                cx = temp;
                temp = (cy * cosCameraPitch - cz * sinCameraPitch) >> 16;
                cz = (cy * sinCameraPitch + cz * cosCameraPitch) >> 16;
                if (cz > 0) {
                    screenX = jvm::idiv((cx << 9), cz);
                    screenY = jvm::idiv((temp << 9), cz);
                    if (screenX < minScreenX) {
                        minScreenX = screenX;
                    }
                    if (screenX > maxScreenX) {
                        maxScreenX = screenX;
                    }
                    if (screenY < minScreenY) {
                        minScreenY = screenY;
                    }
                    if (screenY > maxScreenY) {
                        maxScreenY = screenY;
                    }
                }
            }
            if (pickScreenX >= minScreenX && GlModel::pickScreenX <= maxScreenX && RawModel::pickScreenY >= minScreenY && RawModel::pickScreenY <= maxScreenY) {
                if (pickable) {
                    if (miniMenuPick) {
                        Model::pickResults[MiniMenu::pickResultCount++] = key;
                    }
                    if (roofVisibilityLocPick) {
                        (void)0;
                    }
                } else {
                    if ((vertexX == nullptr) || (vertexY == nullptr) || (vertexZ == nullptr) || (vertexOffsets == nullptr) || (vertexLookup == nullptr) || (triangleVertexA == nullptr) || (triangleVertexB == nullptr) || (triangleVertexC == nullptr)) {
                        if (roofVisibilityLocPick) {
                            (void)0;
                        }
                    } else {
                        if (pickVertexScreenX.length() < uniqueVertexCount) {
                            pickVertexScreenX = jvm::JArray<int>(uniqueVertexCount);
                            pickVertexScreenY = jvm::JArray<int>(uniqueVertexCount);
                        }
                        ci = 0;
                        while (true) {
                            if (ci >= vertexCount) {
                                ci = 0;
                                while (true) {
                                    if (ci >= triangleCount) {
                                        goto processRoofCheck_break1;
                                    }
                                    int16_t triA = triangleVertexA[ci];
                                    int16_t triB = triangleVertexB[ci];
                                    int16_t triC = triangleVertexC[ci];
                                    if (pointWithinTriangle(pickScreenX, RawModel::pickScreenY, pickVertexScreenY[triA], pickVertexScreenY[triB], pickVertexScreenY[triC], pickVertexScreenX[triA], pickVertexScreenX[triB], pickVertexScreenX[triC])) {
                                        if (miniMenuPick) {
                                            Model::pickResults[MiniMenu::pickResultCount++] = key;
                                        }
                                        if (roofVisibilityLocPick) {
                                            (void)0;
                                        }
                                        goto processRoofCheck_break1;
                                    }
                                    ci++;
                                }
                            }
                            cx = vertexX[ci];
                            cy = vertexY[ci];
                            cz = vertexZ[ci];
                            if (yaw != 0) {
                                temp = (cz * sinYaw + cx * cosYaw) >> 16;
                                cz = (cz * cosYaw - cx * sinYaw) >> 16;
                                cx = temp;
                            }
                            cx += sceneX;
                            cy += sceneY;
                            cz += sceneZ;
                            temp = (cz * sinCameraYaw + cx * cosCameraYaw) >> 16;
                            cz = (cz * cosCameraYaw - cx * sinCameraYaw) >> 16;
                            cx = temp;
                            temp = (cy * cosCameraPitch - cz * sinCameraPitch) >> 16;
                            cz = (cy * sinCameraPitch + cz * cosCameraPitch) >> 16;
                            if (cz < 50) {
                                break;
                            }
                            screenX = jvm::idiv((cx << 9), cz);
                            screenY = jvm::idiv((temp << 9), cz);
                            int offsetStart = vertexOffsets[ci];
                            int offsetEnd = vertexOffsets[ci + 1];
                            for (int oi = offsetStart; oi < offsetEnd; oi++) {
                                int uniqueIdx = vertexLookup[oi] - 1;
                                if (uniqueIdx == -1) {
                                    break;
                                }
                                pickVertexScreenX[uniqueIdx] = screenX;
                                pickVertexScreenY[uniqueIdx] = screenY;
                            }
                            ci++;
                        }
                        processRoofCheck_break1:;
                    }
                }
            }
        }
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glPushMatrix();
    gl->glTranslatef((float)sceneX, (float)sceneY, (float)sceneZ);
    gl->glRotatef((float)yaw * 0.17578125f, 0.0f, 1.0f, 0.0f);
    ensureBuffersAndDraw();
    gl->glRotatef((float)(-yaw) * 0.17578125f, 0.0f, 1.0f, 0.0f);
    gl->glTranslatef((float)(-sceneX), (float)(-sceneY), (float)(-sceneZ));
    gl->glPopMatrix();
}

void GlModel::rotateClockwiseAll() {
    if (normalX == nullptr) {
        rotateClockwise();
        return;
    }
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        int temp = vertexZ[i];
        vertexZ[i] = vertexX[i];
        vertexX[i] = -temp;
    }
    for (i = 0; i < uniqueVertexCount; i++) {
        int16_t tempN = normalZ[i];
        normalZ[i] = normalX[i];
        normalX[i] = (int16_t)(-tempN);
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
    if (normalsBuffer != nullptr) {
        normalsBuffer->valid = false;
    }
}

int GlModel::getAmbientIntensity() {
    return (int)ambient;
}

void GlModel::rotateZ(int angle) {
    int sinAngle = MathUtils::sin[angle];
    int cosAngle = MathUtils::cos[angle];
    for (int i = 0; i < vertexCount; i++) {
        int newX = (vertexY[i] * sinAngle + vertexX[i] * cosAngle) >> 16;
        vertexY[i] = (vertexY[i] * cosAngle - vertexX[i] * sinAngle) >> 16;
        vertexX[i] = newX;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

int GlModel::getMaxX() {
    if (!bounds->valid) {
        calculateBounds();
    }
    return (int)bounds->maxX;
}

int GlModel::getMaxZ() {
    if (!bounds->valid) {
        calculateBounds();
    }
    return (int)bounds->maxZ;
}

bool GlModel::canMerge() {
    return mergeable && vertexX != nullptr && normalX != nullptr;
}

int GlModel::getMinZ() {
    if (!bounds->valid) {
        calculateBounds();
    }
    return (int)bounds->minZ;
}

void GlModel::translate(int dx, int dy, int dz) {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] += dx;
        vertexY[i] += dy;
        vertexZ[i] += dz;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

jvm::Ref<Model> GlModel::copyForLoc(bool shareAlpha, bool shareColors, bool shareNormals) {
    return copyToTarget(shareAlpha, shareColors, shareNormals, locCopyTarget, locCopyScratch);
}

void GlModel::mergeNormals(jvm::Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool recolor) {
    jvm::Ref<GlModel> otherModel = jvm::jcast<GlModel>(other);
    if ((triangleCount == 0) || (otherModel->triangleCount == 0)) {
        return;
    }
    int otherVertexCount = otherModel->vertexCount;
    jvm::JArray<int> otherVertexX = otherModel->vertexX;
    jvm::JArray<int> otherVertexY = otherModel->vertexY;
    jvm::JArray<int> otherVertexZ = otherModel->vertexZ;
    jvm::JArray<int16_t> otherNormalX = otherModel->normalX;
    jvm::JArray<int16_t> otherNormalY = otherModel->normalY;
    jvm::JArray<int16_t> otherNormalZ = otherModel->normalZ;
    jvm::JArray<int16_t> otherNormalMag = otherModel->normalMagnitude;
    jvm::JArray<int16_t> recolorSrc;
    jvm::JArray<int16_t> recolorDst;
    jvm::JArray<int16_t> retextureSrc;
    jvm::JArray<int16_t> retextureDst;
    if (recoloring == nullptr) {
        recolorSrc = nullptr;
        recolorDst = nullptr;
        retextureSrc = nullptr;
        retextureDst = nullptr;
    } else {
        recolorSrc = recoloring->recolorSrc;
        recolorDst = recoloring->recolorDst;
        retextureSrc = recoloring->retextureSrc;
        retextureDst = recoloring->retextureDst;
    }
    jvm::JArray<int16_t> otherRecolorSrc;
    jvm::JArray<int16_t> otherRecolorDst;
    jvm::JArray<int16_t> otherRetextureSrc;
    jvm::JArray<int16_t> otherRetextureDst;
    if (otherModel->recoloring == nullptr) {
        otherRecolorSrc = nullptr;
        otherRecolorDst = nullptr;
        otherRetextureSrc = nullptr;
        otherRetextureDst = nullptr;
    } else {
        otherRecolorSrc = otherModel->recoloring->recolorSrc;
        otherRecolorDst = otherModel->recoloring->recolorDst;
        otherRetextureSrc = otherModel->recoloring->retextureSrc;
        otherRetextureDst = otherModel->recoloring->retextureDst;
    }
    jvm::JArray<int> otherOffsets = otherModel->vertexOffsets;
    jvm::JArray<int16_t> otherLookup = otherModel->vertexLookup;
    if (!otherModel->bounds->valid) {
        otherModel->calculateBounds();
    }
    int16_t otherMinY = otherModel->bounds->minY;
    int16_t otherMaxY = otherModel->bounds->maxY;
    int16_t otherMinX = otherModel->bounds->minX;
    int16_t otherMaxX = otherModel->bounds->maxX;
    int16_t otherMinZ = otherModel->bounds->minZ;
    int16_t otherMaxZ = otherModel->bounds->maxZ;
    for (int i = 0; i < vertexCount; i++) {
        int dy = vertexY[i] - offsetY;
        if (dy >= otherMinY && dy <= otherMaxY) {
            int dx = vertexX[i] - offsetX;
            if (dx >= otherMinX && dx <= otherMaxX) {
                int dz = vertexZ[i] - offsetZ;
                if (dz >= otherMinZ && dz <= otherMaxZ) {
                    int thisUniqueIdx = -1;
                    int startOff = vertexOffsets[i];
                    int endOff = vertexOffsets[i + 1];
                    int j = 0;
                    for (j = startOff; j < endOff; j++) {
                        thisUniqueIdx = vertexLookup[j] - 1;
                        if ((thisUniqueIdx == -1) || (normalMagnitude[thisUniqueIdx] != 0)) {
                            break;
                        }
                    }
                    if (thisUniqueIdx != -1) {
                        for (j = 0; j < otherVertexCount; j++) {
                            if (dx == otherVertexX[j] && dz == otherVertexZ[j] && dy == otherVertexY[j]) {
                                int otherUniqueIdx = -1;
                                startOff = otherOffsets[j];
                                endOff = otherOffsets[j + 1];
                                for (int k = startOff; k < endOff; k++) {
                                    otherUniqueIdx = otherLookup[k] - 1;
                                    if ((otherUniqueIdx == -1) || (otherNormalMag[otherUniqueIdx] != 0)) {
                                        break;
                                    }
                                }
                                if (otherUniqueIdx != -1) {
                                    if (recolorSrc == nullptr) {
                                        recoloring = jvm::jnew<GlModelRecoloring>();
                                        recolorSrc = recoloring->recolorSrc = ArrayUtils::copyOfNullable(normalX);
                                        recolorDst = recoloring->recolorDst = ArrayUtils::copyOfNullable(normalY);
                                        retextureSrc = recoloring->retextureSrc = ArrayUtils::copyOfNullable(normalZ);
                                        retextureDst = recoloring->retextureDst = ArrayUtils::copyOfNullable(normalMagnitude);
                                    }
                                    if (otherRecolorSrc == nullptr) {
                                        jvm::Ref<GlModelRecoloring> otherRecoloring = otherModel->recoloring = jvm::jnew<GlModelRecoloring>();
                                        otherRecolorSrc = otherRecoloring->recolorSrc = ArrayUtils::copyOfNullable(otherNormalX);
                                        otherRecolorDst = otherRecoloring->recolorDst = ArrayUtils::copyOfNullable(otherNormalY);
                                        otherRetextureSrc = otherRecoloring->retextureSrc = ArrayUtils::copyOfNullable(otherNormalZ);
                                        otherRetextureDst = otherRecoloring->retextureDst = ArrayUtils::copyOfNullable(otherNormalMag);
                                    }
                                    int16_t nx = normalX[thisUniqueIdx];
                                    int16_t ny = normalY[thisUniqueIdx];
                                    int16_t nz = normalZ[thisUniqueIdx];
                                    int16_t nm = normalMagnitude[thisUniqueIdx];
                                    startOff = otherOffsets[j];
                                    endOff = otherOffsets[j + 1];
                                    int ri = 0;
                                    int uniqueIdx = 0;
                                    for (ri = startOff; ri < endOff; ri++) {
                                        uniqueIdx = otherLookup[ri] - 1;
                                        if (uniqueIdx == -1) {
                                            break;
                                        }
                                        if (otherRetextureDst[uniqueIdx] != 0) {
                                            otherRecolorSrc[uniqueIdx] += nx;
                                            otherRecolorDst[uniqueIdx] += ny;
                                            otherRetextureSrc[uniqueIdx] += nz;
                                            otherRetextureDst[uniqueIdx] += nm;
                                        }
                                    }
                                    nx = otherNormalX[otherUniqueIdx];
                                    ny = otherNormalY[otherUniqueIdx];
                                    nz = otherNormalZ[otherUniqueIdx];
                                    nm = otherNormalMag[otherUniqueIdx];
                                    startOff = vertexOffsets[i];
                                    endOff = vertexOffsets[i + 1];
                                    for (ri = startOff; ri < endOff; ri++) {
                                        uniqueIdx = vertexLookup[ri] - 1;
                                        if (uniqueIdx == -1) {
                                            break;
                                        }
                                        if (retextureDst[uniqueIdx] != 0) {
                                            recolorSrc[uniqueIdx] += nx;
                                            recolorDst[uniqueIdx] += ny;
                                            retextureSrc[uniqueIdx] += nz;
                                            retextureDst[uniqueIdx] += nm;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void GlModel::setCamera(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int64_t key) {
    if (uniqueVertexCount == 0) {
        return;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glPushMatrix();
    if (pitch != 0) {
        gl->glRotatef((float)pitch * 0.17578125f, 1.0f, 0.0f, 0.0f);
    }
    gl->glTranslatef((float)offsetX, (float)offsetY, (float)offsetZ);
    if (yaw != 0) {
        gl->glRotatef((float)yaw * 0.17578125f, 0.0f, 1.0f, 0.0f);
    }
    if (roll != 0) {
        gl->glRotatef((float)(-roll) * 0.17578125f, 0.0f, 0.0f, 1.0f);
    }
    ensureBuffersAndDraw();
    gl->glPopMatrix();
}

int16_t GlModel::findOrCreateVertex(jvm::Ref<RawModel> model, int vertexIndex, int64_t key, int normalX, int normalY, int normalZ, int normalMagnitude, float u, float v) {
    int startOffset = vertexOffsets[vertexIndex];
    int endOffset = vertexOffsets[vertexIndex + 1];
    int insertIdx = 0;
    for (int i = startOffset; i < endOffset; i++) {
        int16_t existing = vertexLookup[i];
        if (existing == 0) {
            insertIdx = i;
            break;
        }
        if (aLongArray10[i] == key) {
            return (int16_t)(existing - 1);
        }
    }
    vertexLookup[insertIdx] = (int16_t)(uniqueVertexCount + 1);
    aLongArray10[insertIdx] = key;
    this->normalX[uniqueVertexCount] = (int16_t)normalX;
    this->normalY[uniqueVertexCount] = (int16_t)normalY;
    this->normalZ[uniqueVertexCount] = (int16_t)normalZ;
    this->normalMagnitude[uniqueVertexCount] = (int16_t)normalMagnitude;
    vertexS[uniqueVertexCount] = u;
    vertexT[uniqueVertexCount] = v;
    return (int16_t)(uniqueVertexCount++);
}

void GlModel::rotateY(int angle) {
    int sinAngle = MathUtils::sin[angle];
    int cosAngle = MathUtils::cos[angle];
    for (int i = 0; i < vertexCount; i++) {
        int newX = (vertexZ[i] * sinAngle + vertexX[i] * cosAngle) >> 16;
        vertexZ[i] = (vertexZ[i] * cosAngle - vertexX[i] * sinAngle) >> 16;
        vertexX[i] = newX;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

void GlModel::transformMaskedBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed, int mask, jvm::JArray<int> matrix) {
    int labelCount = labels.length();
    int count = 0;
    int i = 0;
    int j = 0;
    int vertIdx = 0;
    int rz = 0;
    if (transformType == 0) {
        transformX <<= 4;
        transformY <<= 4;
        transformZ <<= 4;
        count = 0;
        originX = 0;
        originY = 0;
        originZ = 0;
        for (i = 0; i < labelCount; i++) {
            rz = labels[i];
            if (rz < this->boneVertices.length()) {
                jvm::JArray<int> boneVerts = this->boneVertices[rz];
                for (j = 0; j < boneVerts.length(); j++) {
                    vertIdx = boneVerts[j];
                    if ((vertexSources == nullptr) || ((mask & vertexSources[vertIdx]) != 0)) {
                        originX += vertexX[vertIdx];
                        originY += vertexY[vertIdx];
                        originZ += vertexZ[vertIdx];
                        count++;
                    }
                }
            }
        }
        if (count > 0) {
            originX = jvm::idiv(originX, count) + transformX;
            originY = jvm::idiv(originY, count) + transformY;
            originZ = jvm::idiv(originZ, count) + transformZ;
            originValid = true;
        } else {
            originX = transformX;
            originY = transformY;
            originZ = transformZ;
        }
        return;
    }
    jvm::JArray<int> verts;
    int k = 0;
    if (transformType == 1) {
        if (matrix != nullptr) {
            count = (matrix[0] * transformX + matrix[1] * transformY + matrix[2] * transformZ + 16384) >> 15;
            i = (matrix[3] * transformX + matrix[4] * transformY + matrix[5] * transformZ + 16384) >> 15;
            rz = (matrix[6] * transformX + matrix[7] * transformY + matrix[8] * transformZ + 16384) >> 15;
            transformX = count;
            transformY = i;
            transformZ = rz;
        }
        transformX <<= 4;
        transformY <<= 4;
        transformZ <<= 4;
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                verts = this->boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    if ((vertexSources == nullptr) || ((mask & vertexSources[j]) != 0)) {
                        vertexX[j] += transformX;
                        vertexY[j] += transformY;
                        vertexZ[j] += transformZ;
                    }
                }
            }
        }
        return;
    }
    int rx = 0;
    int ry = 0;
    int rResult = 0;
    int sinAngle = 0;
    int cosAngle = 0;
    int rotTemp = 0;
    int sinZ = 0;
    int cosTimeSinZ = 0;
    int sinTimesZ = 0;
    int relY = 0;
    int relZ = 0;
    int pivotX = 0;
    int pivotZ = 0;
    int mi = 0;
    int mj = 0;
    int sum = 0;
    jvm::JArray<int> finalMatrix;
    int fi = 0;
    int fj = 0;
    int fk = 0;
    int li = 0;
    int boneId = 0;
    if (transformType == 2) {
        if (matrix == nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneVertices.length()) {
                    verts = this->boneVertices[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[j]) != 0)) {
                            vertexX[j] -= originX;
                            vertexY[j] -= originY;
                            vertexZ[j] -= originZ;
                            if (transformZ != 0) {
                                vertIdx = MathUtils::sin[transformZ];
                                rx = MathUtils::cos[transformZ];
                                ry = (vertexY[j] * vertIdx + vertexX[j] * rx + 32767) >> 16;
                                vertexY[j] = (vertexY[j] * rx + 32767 - vertexX[j] * vertIdx) >> 16;
                                vertexX[j] = ry;
                            }
                            if (transformX != 0) {
                                vertIdx = MathUtils::sin[transformX];
                                rx = MathUtils::cos[transformX];
                                ry = (vertexY[j] * rx + 32767 - vertexZ[j] * vertIdx) >> 16;
                                vertexZ[j] = (vertexY[j] * vertIdx + vertexZ[j] * rx + 32767) >> 16;
                                vertexY[j] = ry;
                            }
                            if (transformY != 0) {
                                vertIdx = MathUtils::sin[transformY];
                                rx = MathUtils::cos[transformY];
                                ry = (vertexZ[j] * vertIdx + vertexX[j] * rx + 32767) >> 16;
                                vertexZ[j] = (vertexZ[j] * rx + 32767 - vertexX[j] * vertIdx) >> 16;
                                vertexX[j] = ry;
                            }
                            vertexX[j] += originX;
                            vertexY[j] += originY;
                            vertexZ[j] += originZ;
                        }
                    }
                }
            }
            if (delayed && normalX != nullptr) {
                for (count = 0; count < labelCount; count++) {
                    i = labels[count];
                    if (i < this->boneVertices.length()) {
                        verts = this->boneVertices[i];
                        for (k = 0; k < verts.length(); k++) {
                            j = verts[k];
                            if ((vertexSources == nullptr) || ((mask & vertexSources[j]) != 0)) {
                                vertIdx = vertexOffsets[j];
                                rx = vertexOffsets[j + 1];
                                for (ry = vertIdx; ry < rx; ry++) {
                                    rResult = vertexLookup[ry] - 1;
                                    if (rResult == -1) {
                                        break;
                                    }
                                    if (transformZ != 0) {
                                        sinAngle = MathUtils::sin[transformZ];
                                        cosAngle = MathUtils::cos[transformZ];
                                        rotTemp = (normalY[rResult] * sinAngle + normalX[rResult] * cosAngle + 32767) >> 16;
                                        normalY[rResult] = (int16_t)((normalY[rResult] * cosAngle + 32767 - normalX[rResult] * sinAngle) >> 16);
                                        normalX[rResult] = (int16_t)rotTemp;
                                    }
                                    if (transformX != 0) {
                                        sinAngle = MathUtils::sin[transformX];
                                        cosAngle = MathUtils::cos[transformX];
                                        rotTemp = (normalY[rResult] * cosAngle + 32767 - normalZ[rResult] * sinAngle) >> 16;
                                        normalZ[rResult] = (int16_t)((normalY[rResult] * sinAngle + normalZ[rResult] * cosAngle + 32767) >> 16);
                                        normalY[rResult] = (int16_t)rotTemp;
                                    }
                                    if (transformY != 0) {
                                        sinAngle = MathUtils::sin[transformY];
                                        cosAngle = MathUtils::cos[transformY];
                                        rotTemp = (normalZ[rResult] * sinAngle + normalX[rResult] * cosAngle + 32767) >> 16;
                                        normalZ[rResult] = (int16_t)((normalZ[rResult] * cosAngle + 32767 - normalX[rResult] * sinAngle) >> 16);
                                        normalX[rResult] = (int16_t)rotTemp;
                                    }
                                }
                            }
                        }
                    }
                }
                if (normalsBuffer != nullptr) {
                    normalsBuffer->valid = false;
                }
            }
        } else {
            count = matrix[9] << 4;
            i = matrix[10] << 4;
            rz = matrix[11] << 4;
            k = matrix[12] << 4;
            j = matrix[13] << 4;
            vertIdx = matrix[14] << 4;
            if (originValid) {
                rx = (matrix[0] * originX + matrix[3] * originY + matrix[6] * originZ + 16384) >> 15;
                ry = (matrix[1] * originX + matrix[4] * originY + matrix[7] * originZ + 16384) >> 15;
                rResult = (matrix[2] * originX + matrix[5] * originY + matrix[8] * originZ + 16384) >> 15;
                rx += k;
                ry += j;
                rResult += vertIdx;
                originX = rx;
                originY = ry;
                originZ = rResult;
                originValid = false;
            }
            jvm::JArray<int> rotMatrix = jvm::JArray<int>(9);
            ry = MathUtils::cos[transformX] >> 1;
            rResult = MathUtils::sin[transformX] >> 1;
            sinAngle = MathUtils::cos[transformY] >> 1;
            cosAngle = MathUtils::sin[transformY] >> 1;
            rotTemp = MathUtils::cos[transformZ] >> 1;
            sinZ = MathUtils::sin[transformZ] >> 1;
            cosTimeSinZ = (rResult * rotTemp + 16384) >> 15;
            sinTimesZ = (rResult * sinZ + 16384) >> 15;
            rotMatrix[0] = (sinAngle * rotTemp + cosAngle * sinTimesZ + 16384) >> 15;
            rotMatrix[1] = (-sinAngle * sinZ + cosAngle * cosTimeSinZ + 16384) >> 15;
            rotMatrix[2] = (cosAngle * ry + 16384) >> 15;
            rotMatrix[3] = (ry * sinZ + 16384) >> 15;
            rotMatrix[4] = (ry * rotTemp + 16384) >> 15;
            rotMatrix[5] = -rResult;
            rotMatrix[6] = (-cosAngle * rotTemp + sinAngle * sinTimesZ + 16384) >> 15;
            rotMatrix[7] = (cosAngle * sinZ + sinAngle * cosTimeSinZ + 16384) >> 15;
            rotMatrix[8] = (sinAngle * ry + 16384) >> 15;
            int relX = (rotMatrix[0] * -originX + rotMatrix[1] * -originY + rotMatrix[2] * -originZ + 16384) >> 15;
            relY = (rotMatrix[3] * -originX + rotMatrix[4] * -originY + rotMatrix[5] * -originZ + 16384) >> 15;
            relZ = (rotMatrix[6] * -originX + rotMatrix[7] * -originY + rotMatrix[8] * -originZ + 16384) >> 15;
            pivotX = relX + originX;
            int pivotY = relY + originY;
            pivotZ = relZ + originZ;
            jvm::JArray<int> composedMatrix = jvm::JArray<int>(9);
            for (mi = 0; mi < 3; mi++) {
                for (mj = 0; mj < 3; mj++) {
                    sum = 0;
                    for (int mk = 0; mk < 3; mk++) {
                        sum += rotMatrix[mi * 3 + mk] * matrix[mj * 3 + mk];
                    }
                    composedMatrix[mi * 3 + mj] = (sum + 16384) >> 15;
                }
            }
            mi = (rotMatrix[0] * k + rotMatrix[1] * j + rotMatrix[2] * vertIdx + 16384) >> 15;
            mj = (rotMatrix[3] * k + rotMatrix[4] * j + rotMatrix[5] * vertIdx + 16384) >> 15;
            sum = (rotMatrix[6] * k + rotMatrix[7] * j + rotMatrix[8] * vertIdx + 16384) >> 15;
            mi += pivotX;
            mj += pivotY;
            sum += pivotZ;
            finalMatrix = jvm::JArray<int>(9);
            for (fi = 0; fi < 3; fi++) {
                for (fj = 0; fj < 3; fj++) {
                    fk = 0;
                    for (li = 0; li < 3; li++) {
                        fk += matrix[fi * 3 + li] * composedMatrix[fj + li * 3];
                    }
                    finalMatrix[fi * 3 + fj] = (fk + 16384) >> 15;
                }
            }
            fi = (matrix[0] * mi + matrix[1] * mj + matrix[2] * sum + 16384) >> 15;
            fj = (matrix[3] * mi + matrix[4] * mj + matrix[5] * sum + 16384) >> 15;
            fk = (matrix[6] * mi + matrix[7] * mj + matrix[8] * sum + 16384) >> 15;
            fi += count;
            fj += i;
            fk += rz;
            for (li = 0; li < labelCount; li++) {
                boneId = labels[li];
                if (boneId < this->boneVertices.length()) {
                    jvm::JArray<int> boneVertices = this->boneVertices[boneId];
                    for (int bi = 0; bi < boneVertices.length(); bi++) {
                        int vi = boneVertices[bi];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[vi]) != 0)) {
                            int newX = (finalMatrix[0] * vertexX[vi] + finalMatrix[1] * vertexY[vi] + finalMatrix[2] * vertexZ[vi] + 16384) >> 15;
                            int newY = (finalMatrix[3] * vertexX[vi] + finalMatrix[4] * vertexY[vi] + finalMatrix[5] * vertexZ[vi] + 16384) >> 15;
                            int newZ = (finalMatrix[6] * vertexX[vi] + finalMatrix[7] * vertexY[vi] + finalMatrix[8] * vertexZ[vi] + 16384) >> 15;
                            int finalX = newX + fi;
                            int finalY = newY + fj;
                            int finalZ = newZ + fk;
                            vertexX[vi] = finalX;
                            vertexY[vi] = finalY;
                            vertexZ[vi] = finalZ;
                        }
                    }
                }
            }
        }
    } else if (transformType == 3) {
        if (matrix == nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneVertices.length()) {
                    verts = this->boneVertices[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[j]) != 0)) {
                            vertexX[j] -= originX;
                            vertexY[j] -= originY;
                            vertexZ[j] -= originZ;
                            vertexX[j] = (vertexX[j] * transformX) >> 7;
                            vertexY[j] = (vertexY[j] * transformY) >> 7;
                            vertexZ[j] = (vertexZ[j] * transformZ) >> 7;
                            vertexX[j] += originX;
                            vertexY[j] += originY;
                            vertexZ[j] += originZ;
                        }
                    }
                }
            }
        } else {
            count = matrix[9] << 4;
            i = matrix[10] << 4;
            rz = matrix[11] << 4;
            k = matrix[12] << 4;
            j = matrix[13] << 4;
            vertIdx = matrix[14] << 4;
            if (originValid) {
                rx = (matrix[0] * originX + matrix[3] * originY + matrix[6] * originZ + 16384) >> 15;
                ry = (matrix[1] * originX + matrix[4] * originY + matrix[7] * originZ + 16384) >> 15;
                rResult = (matrix[2] * originX + matrix[5] * originY + matrix[8] * originZ + 16384) >> 15;
                rx += k;
                ry += j;
                rResult += vertIdx;
                originX = rx;
                originY = ry;
                originZ = rResult;
                originValid = false;
            }
            rx = (transformX << 15) >> 7;
            ry = (transformY << 15) >> 7;
            rResult = (transformZ << 15) >> 7;
            sinAngle = (rx * -originX + 16384) >> 15;
            cosAngle = (ry * -originY + 16384) >> 15;
            rotTemp = (rResult * -originZ + 16384) >> 15;
            sinZ = sinAngle + originX;
            cosTimeSinZ = cosAngle + originY;
            sinTimesZ = rotTemp + originZ;
            jvm::JArray<int> scaleMatrix = jvm::JArray<int>{(rx * matrix[0] + 16384) >> 15, (rx * matrix[3] + 16384) >> 15, (rx * matrix[6] + 16384) >> 15, (ry * matrix[1] + 16384) >> 15, (ry * matrix[4] + 16384) >> 15, (ry * matrix[7] + 16384) >> 15, (rResult * matrix[2] + 16384) >> 15, (rResult * matrix[5] + 16384) >> 15, (rResult * matrix[8] + 16384) >> 15};
            relY = (rx * k + 16384) >> 15;
            relZ = (ry * j + 16384) >> 15;
            pivotX = (rResult * vertIdx + 16384) >> 15;
            int scalePivotX = relY + sinZ;
            int scalePivotY = relZ + cosTimeSinZ;
            int scalePivotZ = pivotX + sinTimesZ;
            jvm::JArray<int> scaleComposed = jvm::JArray<int>(9);
            int si = 0;
            for (pivotZ = 0; pivotZ < 3; pivotZ++) {
                for (si = 0; si < 3; si++) {
                    mi = 0;
                    for (mj = 0; mj < 3; mj++) {
                        mi += matrix[pivotZ * 3 + mj] * scaleMatrix[si + mj * 3];
                    }
                    scaleComposed[pivotZ * 3 + si] = (mi + 16384) >> 15;
                }
            }
            pivotZ = (matrix[0] * scalePivotX + matrix[1] * scalePivotY + matrix[2] * scalePivotZ + 16384) >> 15;
            si = (matrix[3] * scalePivotX + matrix[4] * scalePivotY + matrix[5] * scalePivotZ + 16384) >> 15;
            mi = (matrix[6] * scalePivotX + matrix[7] * scalePivotY + matrix[8] * scalePivotZ + 16384) >> 15;
            pivotZ += count;
            si += i;
            mi += rz;
            for (mj = 0; mj < labelCount; mj++) {
                sum = labels[mj];
                if (sum < this->boneVertices.length()) {
                    finalMatrix = this->boneVertices[sum];
                    for (fi = 0; fi < finalMatrix.length(); fi++) {
                        fj = finalMatrix[fi];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[fj]) != 0)) {
                            fk = (scaleComposed[0] * vertexX[fj] + scaleComposed[1] * vertexY[fj] + scaleComposed[2] * vertexZ[fj] + 16384) >> 15;
                            li = (scaleComposed[3] * vertexX[fj] + scaleComposed[4] * vertexY[fj] + scaleComposed[5] * vertexZ[fj] + 16384) >> 15;
                            boneId = (scaleComposed[6] * vertexX[fj] + scaleComposed[7] * vertexY[fj] + scaleComposed[8] * vertexZ[fj] + 16384) >> 15;
                            int resultX = fk + pivotZ;
                            int resultY = li + si;
                            int resultZ = boneId + mi;
                            vertexX[fj] = resultX;
                            vertexY[fj] = resultY;
                            vertexZ[fj] = resultZ;
                        }
                    }
                }
            }
        }
    } else if (transformType == 5) {
        if (boneTriangles != nullptr && triangleAlpha != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < boneTriangles.length()) {
                    verts = boneTriangles[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        if ((triangleSources == nullptr) || ((mask & triangleSources[j]) != 0)) {
                            vertIdx = (triangleAlpha[j] & 0xFF) + transformX * 8;
                            if (vertIdx < 0) {
                                vertIdx = 0;
                            } else if (vertIdx > 255) {
                                vertIdx = 255;
                            }
                            triangleAlpha[j] = (int8_t)vertIdx;
                        }
                    }
                    if (verts.length() > 0) {
                        colorBuffer->valid = false;
                    }
                }
            }
        }
    } else if (transformType == 7 && boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneTriangles.length()) {
                verts = boneTriangles[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    if ((triangleSources == nullptr) || ((mask & triangleSources[j]) != 0)) {
                        vertIdx = triangleColors[j] & 0xFFFF;
                        rx = (vertIdx >> 10) & 0x3F;
                        ry = (vertIdx >> 7) & 0x7;
                        rResult = vertIdx & 0x7F;
                        int newHue = (rx + transformX) & 0x3F;
                        ry += transformY / 4;
                        if (ry < 0) {
                            ry = 0;
                        } else if (ry > 7) {
                            ry = 7;
                        }
                        rResult += transformZ;
                        if (rResult < 0) {
                            rResult = 0;
                        } else if (rResult > 127) {
                            rResult = 127;
                        }
                        triangleColors[j] = (int16_t)((newHue << 10) | (ry << 7) | rResult);
                    }
                }
                if (verts.length() > 0) {
                    colorBuffer->valid = false;
                }
            }
        }
    }
}

int GlModel::getMinY() {
    if (!bounds->valid) {
        calculateBounds();
    }
    return (int)bounds->minY;
}

void GlModel::createBones() {
    jvm::JArray<int> counts;
    int maxBone = 0;
    int count = 0;
    int i = 0;
    int boneId = 0;
    if (vertexBones != nullptr) {
        counts = jvm::JArray<int>(256);
        maxBone = 0;
        for (i = 0; i < vertexCount; i++) {
            boneId = vertexBones[i] & 0xFF;
            count = counts[boneId]++;
            if (boneId > maxBone) {
                maxBone = boneId;
            }
        }
        boneVertices = jvm::JArray<jvm::JArray<int> >(maxBone + 1);
        for (i = 0; i <= maxBone; i++) {
            boneVertices[i] = jvm::JArray<int>(counts[i]);
            counts[i] = 0;
        }
        i = 0;
        while (i < vertexCount) {
            boneId = vertexBones[i] & 0xFF;
            [&]() -> int { jvm::JArray<int> seq1 = boneVertices[boneId]; int seq2 = counts[boneId]++; return seq1[seq2] = i++; }();
        }
        vertexBones = nullptr;
    }
    if (triangleBones == nullptr) {
        return;
    }
    counts = jvm::JArray<int>(256);
    maxBone = 0;
    for (i = 0; i < triangleCount; i++) {
        boneId = triangleBones[i] & 0xFF;
        count = counts[boneId]++;
        if (boneId > maxBone) {
            maxBone = boneId;
        }
    }
    boneTriangles = jvm::JArray<jvm::JArray<int> >(maxBone + 1);
    for (i = 0; i <= maxBone; i++) {
        boneTriangles[i] = jvm::JArray<int>(counts[i]);
        counts[i] = 0;
    }
    i = 0;
    while (i < triangleCount) {
        boneId = triangleBones[i] & 0xFF;
        [&]() -> int { jvm::JArray<int> seq3 = boneTriangles[boneId]; int seq4 = counts[boneId]++; return seq3[seq4] = i++; }();
    }
    triangleBones = nullptr;
}

void GlModel::setDiffuseIntensity(int value) {
    contrast = (int16_t)value;
    if (normalsBuffer != nullptr) {
        normalsBuffer->valid = false;
    }
}

void GlModel::rotate180All() {
    if (normalX == nullptr) {
        rotate180();
        return;
    }
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        vertexX[i] = -vertexX[i];
        vertexZ[i] = -vertexZ[i];
    }
    for (i = 0; i < uniqueVertexCount; i++) {
        normalX[i] = (int16_t)(-normalX[i]);
        normalZ[i] = (int16_t)(-normalZ[i]);
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
    if (normalsBuffer != nullptr) {
        normalsBuffer->valid = false;
    }
}

void GlModel::resize(int scaleX, int scaleY, int scaleZ) {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] = (vertexX[i] * scaleX) >> 7;
        vertexY[i] = (vertexY[i] * scaleY) >> 7;
        vertexZ[i] = (vertexZ[i] * scaleZ) >> 7;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

jvm::Ref<Model> GlModel::copyForEntity(bool shareAlpha, bool shareColors, bool shareNormals) {
    return copyToTarget(shareAlpha, shareColors, shareNormals, entityCopyTarget, entityCopyScratch);
}

void GlModel::rotate180() {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] = -vertexX[i];
        vertexZ[i] = -vertexZ[i];
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

void GlModel::buildIndexBuffer() {
    if (tempBuffer->data.length() < uniqueVertexCount * 12) {
        tempBuffer = jvm::jnew<Buffer>((uniqueVertexCount + 100) * 12);
    } else {
        tempBuffer->offset = 0;
    }
    int i = 0;
    if (GlRenderer::bigEndian) {
        for (i = 0; i < triangleCount; i++) {
            tempBuffer->p4((int)triangleVertexA[i]);
            tempBuffer->p4((int)triangleVertexB[i]);
            tempBuffer->p4((int)triangleVertexC[i]);
        }
    } else {
        for (i = 0; i < triangleCount; i++) {
            tempBuffer->ip4((int)triangleVertexA[i]);
            tempBuffer->ip4((int)triangleVertexB[i]);
            tempBuffer->ip4((int)triangleVertexC[i]);
        }
    }
    if (!GlRenderer::arbVboSupported) {
        jvm::Ref<jext::java_nio_ByteBuffer> directBuffer = jext::java_nio_ByteBuffer::allocateDirect(tempBuffer->offset);
        directBuffer->put(tempBuffer->data, 0, tempBuffer->offset);
        directBuffer->flip();
        indexBuffer->valid = true;
        indexBuffer->buffer = directBuffer;
        indexBuffer->vbo = nullptr;
        return;
    }
    jvm::Ref<GlVertexBufferObject> vbo = jvm::jnew<GlVertexBufferObject>();
    jvm::Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(tempBuffer->data, 0, tempBuffer->offset);
    vbo->setArrayBuffer(buffer);
    indexBuffer->valid = true;
    indexBuffer->buffer = nullptr;
    indexBuffer->vbo = vbo;
}

void GlModel::setAmbientIntensity(int value) {
    ambient = (int16_t)value;
    colorBuffer->valid = false;
}

bool GlModel::hasAnimationBones() {
    if (boneVertices == nullptr) {
        return false;
    }
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] <<= 4;
        vertexY[i] <<= 4;
        vertexZ[i] <<= 4;
    }
    originX = 0;
    originY = 0;
    originZ = 0;
    return true;
}

void GlModel::retexture(int16_t oldTexture, int16_t newTexture) {
    int i = 0;
    for (i = 0; i < triangleCount; i++) {
        if (triangleTextures[i] == oldTexture) {
            triangleTextures[i] = newTexture;
        }
    }
    i = 0;
    int oldSpeed = 0;
    if (oldTexture != -1) {
        i = Rasteriser::textureProvider->getTextureBrightness(oldTexture & 0xFFFF);
        oldSpeed = Rasteriser::textureProvider->getTextureSpeed(oldTexture & 0xFFFF);
    }
    int newBrightness = 0;
    int newSpeed = 0;
    if (newTexture != -1) {
        newBrightness = Rasteriser::textureProvider->getTextureBrightness(newTexture & 0xFFFF);
        newSpeed = Rasteriser::textureProvider->getTextureSpeed(newTexture & 0xFFFF);
    }
    if ((i != newBrightness) || (oldSpeed != newSpeed)) {
        colorBuffer->valid = false;
    }
}

void GlModel::calculateBounds() {
    int minX = 32767;
    int minY = 32767;
    int minZ = 32767;
    int maxX = -32768;
    int maxY = -32768;
    int maxZ = -32768;
    int maxCylinderRadiusSquared = 0;
    int maxSphereRadiusSquared = 0;
    for (int i = 0; i < vertexCount; i++) {
        int x = vertexX[i];
        int y = vertexY[i];
        int z = vertexZ[i];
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
        int cylinderRadiusSquared = x * x + z * z;
        if (cylinderRadiusSquared > maxCylinderRadiusSquared) {
            maxCylinderRadiusSquared = cylinderRadiusSquared;
        }
        int sphereRadiusSquared = x * x + z * z + y * y;
        if (sphereRadiusSquared > maxSphereRadiusSquared) {
            maxSphereRadiusSquared = sphereRadiusSquared;
        }
    }
    bounds->minX = (int16_t)minX;
    bounds->maxX = (int16_t)maxX;
    bounds->minY = (int16_t)minY;
    bounds->maxY = (int16_t)maxY;
    bounds->minZ = (int16_t)minZ;
    bounds->maxZ = (int16_t)maxZ;
    bounds->cylinderRadius = (int16_t)jvm::d2i((std::sqrt((double)maxCylinderRadiusSquared) + 0.99));
    std::sqrt((double)maxSphereRadiusSquared);
    bounds->valid = true;
}

void GlModel::recolor(int16_t oldColor, int16_t newColor) {
    for (int i = 0; i < triangleCount; i++) {
        if (triangleColors[i] == oldColor) {
            triangleColors[i] = newColor;
        }
    }
    colorBuffer->valid = false;
}

void GlModel::alignToTerrain(int type, int blendFactor, jvm::Ref<GlModel> model, jvm::JArray<jvm::JArray<int> > tileHeights, jvm::JArray<jvm::JArray<int> > renderHeights, int sceneX, int baseHeight, int sceneZ) {
    if (!model->bounds->valid) {
        model->calculateBounds();
    }
    int minX = sceneX + model->bounds->minX;
    int maxX = sceneX + model->bounds->maxX;
    int minZ = sceneZ + model->bounds->minZ;
    int maxZ = sceneZ + model->bounds->maxZ;
    if (((type == 1) || (type == 2) || (type == 3) || (type == 5)) && ((minX < 0) || ((maxX + 128) >> 7 >= tileHeights.length()) || (minZ < 0) || ((maxZ + 128) >> 7 >= tileHeights[0].length()))) {
        return;
    }
    if ((type == 4) || (type == 5)) {
        if (renderHeights == nullptr) {
            return;
        }
        if ((minX < 0) || ((maxX + 128) >> 7 >= renderHeights.length()) || (minZ < 0) || ((maxZ + 128) >> 7 >= renderHeights[0].length())) {
            return;
        }
    } else {
        minX >>= 7;
        maxX = (maxX + 127) >> 7;
        minZ >>= 7;
        maxZ = (maxZ + 127) >> 7;
        if (tileHeights[minX][minZ] == baseHeight && tileHeights[maxX][minZ] == baseHeight && tileHeights[minX][maxZ] == baseHeight && tileHeights[maxX][maxZ] == baseHeight) {
            return;
        }
    }
    int i = 0;
    int wx = 0;
    int wz = 0;
    int fracX = 0;
    int fracZ = 0;
    int tileX = 0;
    int tileZ = 0;
    int heightNW = 0;
    int heightSW = 0;
    int heightInterp = 0;
    if (type == 1) {
        for (i = 0; i < vertexCount; i++) {
            wx = vertexX[i] + sceneX;
            wz = vertexZ[i] + sceneZ;
            fracX = wx & 0x7F;
            fracZ = wz & 0x7F;
            tileX = wx >> 7;
            tileZ = wz >> 7;
            heightNW = (tileHeights[tileX][tileZ] * (128 - fracX) + tileHeights[tileX + 1][tileZ] * fracX) >> 7;
            heightSW = (tileHeights[tileX][tileZ + 1] * (128 - fracX) + tileHeights[tileX + 1][tileZ + 1] * fracX) >> 7;
            heightInterp = (heightNW * (128 - fracZ) + heightSW * fracZ) >> 7;
            vertexY[i] = vertexY[i] + heightInterp - baseHeight;
        }
    } else {
        int heightSW2 = 0;
        int interpHeight = 0;
        if (type == 2) {
            int16_t minBoundsY = model->bounds->minY;
            for (wx = 0; wx < vertexCount; wx++) {
                wz = jvm::idiv((vertexY[wx] << 16), minBoundsY);
                if (wz < blendFactor) {
                    fracX = vertexX[wx] + sceneX;
                    fracZ = vertexZ[wx] + sceneZ;
                    tileX = fracX & 0x7F;
                    tileZ = fracZ & 0x7F;
                    heightNW = fracX >> 7;
                    heightSW = fracZ >> 7;
                    heightInterp = (tileHeights[heightNW][heightSW] * (128 - tileX) + tileHeights[heightNW + 1][heightSW] * tileX) >> 7;
                    heightSW2 = (tileHeights[heightNW][heightSW + 1] * (128 - tileX) + tileHeights[heightNW + 1][heightSW + 1] * tileX) >> 7;
                    interpHeight = (heightInterp * (128 - tileZ) + heightSW2 * tileZ) >> 7;
                    vertexY[wx] += jvm::idiv((interpHeight - baseHeight) * (blendFactor - wz), blendFactor);
                }
            }
        } else if (type == 3) {
            i = (blendFactor & 0xFF) * 4;
            wx = ((blendFactor >> 8) & 0xFF) * 4;
            alignToTerrain(tileHeights, sceneX, baseHeight, sceneZ, i, wx);
        } else if (type == 4) {
            i = model->bounds->maxY - model->bounds->minY;
            for (wx = 0; wx < vertexCount; wx++) {
                wz = vertexX[wx] + sceneX;
                fracX = vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightNW = fracX >> 7;
                heightSW = (renderHeights[tileZ][heightNW] * (128 - fracZ) + renderHeights[tileZ + 1][heightNW] * fracZ) >> 7;
                heightInterp = (renderHeights[tileZ][heightNW + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightNW + 1] * fracZ) >> 7;
                heightSW2 = (heightSW * (128 - tileX) + heightInterp * tileX) >> 7;
                vertexY[wx] = vertexY[wx] + heightSW2 + i - baseHeight;
            }
        } else if (type == 5) {
            i = model->bounds->maxY - model->bounds->minY;
            for (wx = 0; wx < vertexCount; wx++) {
                wz = vertexX[wx] + sceneX;
                fracX = vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightNW = fracX >> 7;
                heightSW = (tileHeights[tileZ][heightNW] * (128 - fracZ) + tileHeights[tileZ + 1][heightNW] * fracZ) >> 7;
                heightInterp = (tileHeights[tileZ][heightNW + 1] * (128 - fracZ) + tileHeights[tileZ + 1][heightNW + 1] * fracZ) >> 7;
                heightSW2 = (heightSW * (128 - tileX) + heightInterp * tileX) >> 7;
                heightSW = (renderHeights[tileZ][heightNW] * (128 - fracZ) + renderHeights[tileZ + 1][heightNW] * fracZ) >> 7;
                heightInterp = (renderHeights[tileZ][heightNW + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightNW + 1] * fracZ) >> 7;
                interpHeight = (heightSW * (128 - tileX) + heightInterp * tileX) >> 7;
                int heightDiff = heightSW2 - interpHeight;
                vertexY[wx] = ((jvm::idiv((vertexY[wx] << 8), i) * heightDiff) >> 8) - (baseHeight - heightSW2);
            }
        }
    }
    vertexBuffer->valid = false;
    bounds->valid = false;
}

void GlModel::uploadBuffers(bool releaseVertices, bool releaseColors, bool releaseNormals, bool buildIndex, bool releaseBones, bool pack) {
    if (updateFlags != 0) {
        throw jvm::IllegalArgumentException();
    } else if (uniqueVertexCount != 0) {
        if (pack) {
            bool needsColorUpdate = !colorBuffer->valid && (releaseColors || (releaseNormals && !Preferences::highDetailLighting));
            packInterleavedVertexData(false, !vertexBuffer->valid && releaseVertices, needsColorUpdate, normalsBuffer != nullptr && !normalsBuffer->valid && releaseNormals, !texCoordBuffer->valid);
            if (!indexBuffer->valid && buildIndex && releaseColors) {
                buildIndexBuffer();
            }
        }
        if (releaseVertices) {
            if (vertexBuffer->valid) {
                if (!bounds->valid) {
                    calculateBounds();
                }
                vertexX = nullptr;
                vertexY = nullptr;
                vertexZ = nullptr;
                vertexLookup = nullptr;
                vertexOffsets = nullptr;
            } else {
                deferredReleaseFlags = (int8_t)(deferredReleaseFlags | 0x1);
            }
        }
        if (releaseColors) {
            if (colorBuffer->valid) {
                triangleColors = nullptr;
                triangleAlpha = nullptr;
            } else {
                deferredReleaseFlags = (int8_t)(deferredReleaseFlags | 0x2);
            }
        }
        if (releaseNormals && Preferences::highDetailLighting) {
            if (normalsBuffer->valid) {
                normalX = nullptr;
                normalY = nullptr;
                normalZ = nullptr;
                normalMagnitude = nullptr;
            } else {
                deferredReleaseFlags = (int8_t)(deferredReleaseFlags | 0x4);
            }
        }
        if (texCoordBuffer->valid) {
            vertexS = nullptr;
            vertexT = nullptr;
        } else {
            deferredReleaseFlags = (int8_t)(deferredReleaseFlags | 0x8);
        }
        if (buildIndex && releaseColors) {
            if (indexBuffer->valid && colorBuffer->valid) {
                triangleVertexA = nullptr;
                triangleVertexB = nullptr;
                triangleVertexC = nullptr;
            } else {
                deferredReleaseFlags = (int8_t)(deferredReleaseFlags | 0x10);
            }
        }
        if (releaseBones) {
            vertexBones = nullptr;
            triangleBones = nullptr;
            boneVertices = nullptr;
            boneTriangles = nullptr;
        }
    }
}

void GlModel::packInterleavedVertexData(bool useVbo, bool packVertices, bool packColors, bool packNormals, bool packTexCoords) {
    int stride = 0;
    if (packVertices) {
        vertexBuffer->pointer = 0;
        stride += 12;
    }
    if (packColors) {
        colorBuffer->pointer = stride;
        stride += 4;
    }
    if (packNormals) {
        normalsBuffer->pointer = stride;
        stride += 12;
    }
    if (packTexCoords) {
        texCoordBuffer->pointer = stride;
        stride += 8;
    }
    if (stride == 0) {
        return;
    }
    if (tempBuffer->data.length() < uniqueVertexCount * stride) {
        tempBuffer = jvm::jnew<Buffer>((uniqueVertexCount + 100) * stride);
    } else {
        tempBuffer->offset = 0;
    }
    int i = 0;
    int bitsX = 0;
    int bitsY = 0;
    int bitsZ = 0;
    int startOff = 0;
    int endOff = 0;
    int oi = 0;
    if (packVertices) {
        int uniqueIdx = 0;
        if (GlRenderer::bigEndian) {
            for (i = 0; i < vertexCount; i++) {
                bitsX = jvm::floatToRawIntBits((float)vertexX[i]);
                bitsY = jvm::floatToRawIntBits((float)vertexY[i]);
                bitsZ = jvm::floatToRawIntBits((float)vertexZ[i]);
                startOff = vertexOffsets[i];
                endOff = vertexOffsets[i + 1];
                for (oi = startOff; oi < endOff; oi++) {
                    uniqueIdx = vertexLookup[oi] - 1;
                    if (uniqueIdx == -1) {
                        break;
                    }
                    tempBuffer->offset = uniqueIdx * stride;
                    tempBuffer->p4(bitsX);
                    tempBuffer->p4(bitsY);
                    tempBuffer->p4(bitsZ);
                }
            }
        } else {
            for (i = 0; i < vertexCount; i++) {
                bitsX = jvm::floatToRawIntBits((float)vertexX[i]);
                bitsY = jvm::floatToRawIntBits((float)vertexY[i]);
                bitsZ = jvm::floatToRawIntBits((float)vertexZ[i]);
                startOff = vertexOffsets[i];
                endOff = vertexOffsets[i + 1];
                for (oi = startOff; oi < endOff; oi++) {
                    uniqueIdx = vertexLookup[oi] - 1;
                    if (uniqueIdx == -1) {
                        break;
                    }
                    tempBuffer->offset = uniqueIdx * stride;
                    tempBuffer->ip4(bitsX);
                    tempBuffer->ip4(bitsY);
                    tempBuffer->ip4(bitsZ);
                }
            }
        }
    }
    if (packColors) {
        if (Preferences::highDetailLighting) {
            for (i = 0; i < triangleCount; i++) {
                bitsX = packColorToRGBA((int)triangleColors[i], triangleTextures[i], (int)ambient, triangleAlpha[i]);
                tempBuffer->offset = colorBuffer->pointer + triangleVertexA[i] * stride;
                tempBuffer->p4(bitsX);
                tempBuffer->offset = colorBuffer->pointer + triangleVertexB[i] * stride;
                tempBuffer->p4(bitsX);
                tempBuffer->offset = colorBuffer->pointer + triangleVertexC[i] * stride;
                tempBuffer->p4(bitsX);
            }
        } else {
            i = jvm::f2i(FogManager::light0Position[0]);
            bitsX = jvm::f2i(FogManager::light0Position[1]);
            bitsY = jvm::f2i(FogManager::light0Position[2]);
            bitsZ = jvm::d2i(std::sqrt((double)(i * i + bitsX * bitsX + bitsY * bitsY)));
            startOff = jvm::f2i(((float)ambient * 1.3f));
            endOff = (contrast * bitsZ) >> 8;
            for (oi = 0; oi < triangleCount; oi++) {
                int16_t vertA = triangleVertexA[oi];
                int16_t magA = normalMagnitude[vertA];
                int lightnessA = 0;
                if (magA < 0) {
                    lightnessA = -magA - 1;
                } else {
                    if (magA == 0) {
                        lightnessA = startOff + jvm::idiv((i * normalX[vertA] + bitsX * normalY[vertA] + bitsY * normalZ[vertA]), (endOff + endOff / 2));
                    } else {
                        lightnessA = startOff + jvm::idiv((i * normalX[vertA] + bitsX * normalY[vertA] + bitsY * normalZ[vertA]), (endOff * magA));
                    }
                    if (lightnessA < 0) {
                        lightnessA = 0;
                    } else if (lightnessA > 16384) {
                        lightnessA = 16384;
                    }
                    normalMagnitude[vertA] = (int16_t)(-lightnessA - 1);
                }
                int16_t vertB = triangleVertexB[oi];
                int16_t magB = normalMagnitude[vertB];
                int lightnessB = 0;
                if (magB < 0) {
                    lightnessB = -magB - 1;
                } else {
                    if (magB == 0) {
                        lightnessB = startOff + jvm::idiv((i * normalX[vertB] + bitsX * normalY[vertB] + bitsY * normalZ[vertB]), (endOff + endOff / 2));
                    } else {
                        lightnessB = startOff + jvm::idiv((i * normalX[vertB] + bitsX * normalY[vertB] + bitsY * normalZ[vertB]), (endOff * magB));
                    }
                    if (lightnessB < 0) {
                        lightnessB = 0;
                    } else if (lightnessB > 16384) {
                        lightnessB = 16384;
                    }
                    normalMagnitude[vertB] = (int16_t)(-lightnessB - 1);
                }
                int16_t vertC = triangleVertexC[oi];
                int16_t magC = normalMagnitude[vertC];
                int lightnessC = 0;
                if (magC < 0) {
                    lightnessC = -magC - 1;
                } else {
                    if (magC == 0) {
                        lightnessC = startOff + jvm::idiv((i * normalX[vertC] + bitsX * normalY[vertC] + bitsY * normalZ[vertC]), (endOff + endOff / 2));
                    } else {
                        lightnessC = startOff + jvm::idiv((i * normalX[vertC] + bitsX * normalY[vertC] + bitsY * normalZ[vertC]), (endOff * magC));
                    }
                    if (lightnessC < 0) {
                        lightnessC = 0;
                    } else if (lightnessC > 16384) {
                        lightnessC = 16384;
                    }
                    normalMagnitude[vertC] = (int16_t)(-lightnessC - 1);
                }
                int colorA = packColorToRGBA((int)triangleColors[oi], triangleTextures[oi], lightnessA, triangleAlpha[oi]);
                int colorB = packColorToRGBA((int)triangleColors[oi], triangleTextures[oi], lightnessB, triangleAlpha[oi]);
                int colorC = packColorToRGBA((int)triangleColors[oi], triangleTextures[oi], lightnessC, triangleAlpha[oi]);
                tempBuffer->offset = colorBuffer->pointer + vertA * stride;
                tempBuffer->p4(colorA);
                tempBuffer->offset = colorBuffer->pointer + vertB * stride;
                tempBuffer->p4(colorB);
                tempBuffer->offset = colorBuffer->pointer + vertC * stride;
                tempBuffer->p4(colorC);
            }
            normalX = nullptr;
            normalY = nullptr;
            normalZ = nullptr;
        }
    }
    if (packNormals) {
        float normalScale = 3.0f / (float)contrast;
        float normalScaleZero = 3.0f / (float)(contrast + contrast / 2);
        tempBuffer->offset = normalsBuffer->pointer;
        int16_t magnitude = 0;
        float adjustedScale = 0;
        if (GlRenderer::bigEndian) {
            for (bitsY = 0; bitsY < uniqueVertexCount; bitsY++) {
                magnitude = normalMagnitude[bitsY];
                if (magnitude == 0) {
                    tempBuffer->pFloat((float)normalX[bitsY] * normalScaleZero);
                    tempBuffer->pFloat((float)normalY[bitsY] * normalScaleZero);
                    tempBuffer->pFloat((float)normalZ[bitsY] * normalScaleZero);
                } else {
                    adjustedScale = normalScale / (float)magnitude;
                    tempBuffer->pFloat((float)normalX[bitsY] * adjustedScale);
                    tempBuffer->pFloat((float)normalY[bitsY] * adjustedScale);
                    tempBuffer->pFloat((float)normalZ[bitsY] * adjustedScale);
                }
                tempBuffer->offset += stride - 12;
            }
        } else {
            for (bitsY = 0; bitsY < uniqueVertexCount; bitsY++) {
                magnitude = normalMagnitude[bitsY];
                if (magnitude == 0) {
                    tempBuffer->gFloat((float)normalX[bitsY] * normalScaleZero);
                    tempBuffer->gFloat((float)normalY[bitsY] * normalScaleZero);
                    tempBuffer->gFloat((float)normalZ[bitsY] * normalScaleZero);
                } else {
                    adjustedScale = normalScale / (float)magnitude;
                    tempBuffer->gFloat((float)normalX[bitsY] * adjustedScale);
                    tempBuffer->gFloat((float)normalY[bitsY] * adjustedScale);
                    tempBuffer->gFloat((float)normalZ[bitsY] * adjustedScale);
                }
                tempBuffer->offset += stride - 12;
            }
        }
    }
    if (packTexCoords) {
        tempBuffer->offset = texCoordBuffer->pointer;
        if (GlRenderer::bigEndian) {
            for (i = 0; i < uniqueVertexCount; i++) {
                tempBuffer->pFloat(vertexS[i]);
                tempBuffer->pFloat(vertexT[i]);
                tempBuffer->offset += stride - 8;
            }
        } else {
            for (i = 0; i < uniqueVertexCount; i++) {
                tempBuffer->gFloat(vertexS[i]);
                tempBuffer->gFloat(vertexT[i]);
                tempBuffer->offset += stride - 8;
            }
        }
    }
    tempBuffer->offset = stride * uniqueVertexCount;
    jvm::Ref<jext::java_nio_ByteBuffer> byteBuffer;
    if (useVbo) {
        if (arbVboSupported) {
            byteBuffer = jext::java_nio_ByteBuffer::wrap(tempBuffer->data, 0, tempBuffer->offset);
            if (interleavedVbo == nullptr) {
                interleavedVbo = jvm::jnew<GlVertexBufferObject>(true);
                interleavedVbo->setArrayBuffer(byteBuffer);
            } else {
                interleavedVbo->updateArrayBuffer(byteBuffer);
            }
            if (packVertices) {
                vertexBuffer->valid = true;
                vertexBuffer->buffer = nullptr;
                vertexBuffer->vbo = interleavedVbo;
                vertexBuffer->stride = stride;
            }
            if (packColors) {
                colorBuffer->valid = true;
                colorBuffer->buffer = nullptr;
                colorBuffer->vbo = interleavedVbo;
                colorBuffer->stride = stride;
            }
            if (packNormals) {
                normalsBuffer->valid = true;
                normalsBuffer->buffer = nullptr;
                normalsBuffer->vbo = interleavedVbo;
                normalsBuffer->stride = stride;
            }
            if (packTexCoords) {
                texCoordBuffer->valid = true;
                texCoordBuffer->buffer = nullptr;
                texCoordBuffer->vbo = interleavedVbo;
                texCoordBuffer->stride = stride;
            }
        } else {
            if ((aByteBuffer9 == nullptr) || (aByteBuffer9->capacity() < tempBuffer->offset)) {
                aByteBuffer9 = jext::java_nio_ByteBuffer::allocateDirect(tempBuffer->offset + stride * 100);
            } else {
                aByteBuffer9->clear();
            }
            aByteBuffer9->put(tempBuffer->data, 0, tempBuffer->offset);
            aByteBuffer9->flip();
            if (packVertices) {
                vertexBuffer->valid = true;
                vertexBuffer->buffer = aByteBuffer9;
                vertexBuffer->vbo = nullptr;
                vertexBuffer->stride = stride;
            }
            if (packColors) {
                colorBuffer->valid = true;
                colorBuffer->buffer = aByteBuffer9;
                vertexBuffer->vbo = nullptr;
                colorBuffer->stride = stride;
            }
            if (packNormals) {
                normalsBuffer->valid = true;
                normalsBuffer->buffer = aByteBuffer9;
                normalsBuffer->vbo = nullptr;
                normalsBuffer->stride = stride;
            }
            if (packTexCoords) {
                texCoordBuffer->valid = true;
                texCoordBuffer->buffer = aByteBuffer9;
                texCoordBuffer->vbo = nullptr;
                texCoordBuffer->stride = stride;
            }
        }
    } else if (GlRenderer::arbVboSupported) {
        jvm::Ref<GlVertexBufferObject> vbo = jvm::jnew<GlVertexBufferObject>();
        jvm::Ref<jext::java_nio_ByteBuffer> wrappedBuffer = jext::java_nio_ByteBuffer::wrap(tempBuffer->data, 0, tempBuffer->offset);
        vbo->setArrayBuffer(wrappedBuffer);
        if (packVertices) {
            vertexBuffer->valid = true;
            vertexBuffer->buffer = nullptr;
            vertexBuffer->vbo = vbo;
            vertexBuffer->stride = stride;
        }
        if (packColors) {
            colorBuffer->valid = true;
            colorBuffer->buffer = nullptr;
            colorBuffer->vbo = vbo;
            colorBuffer->stride = stride;
        }
        if (packNormals) {
            normalsBuffer->valid = true;
            normalsBuffer->buffer = nullptr;
            normalsBuffer->vbo = vbo;
            normalsBuffer->stride = stride;
        }
        if (packTexCoords) {
            texCoordBuffer->valid = true;
            texCoordBuffer->buffer = nullptr;
            texCoordBuffer->vbo = vbo;
            texCoordBuffer->stride = stride;
        }
    } else {
        byteBuffer = jext::java_nio_ByteBuffer::allocateDirect(tempBuffer->offset);
        byteBuffer->put(tempBuffer->data, 0, tempBuffer->offset);
        byteBuffer->flip();
        if (packVertices) {
            vertexBuffer->valid = true;
            vertexBuffer->buffer = byteBuffer;
            vertexBuffer->vbo = nullptr;
            vertexBuffer->stride = stride;
        }
        if (packColors) {
            colorBuffer->valid = true;
            colorBuffer->buffer = byteBuffer;
            vertexBuffer->vbo = nullptr;
            colorBuffer->stride = stride;
        }
        if (packNormals) {
            normalsBuffer->valid = true;
            normalsBuffer->buffer = byteBuffer;
            normalsBuffer->vbo = nullptr;
            normalsBuffer->stride = stride;
        }
        if (packTexCoords) {
            texCoordBuffer->valid = true;
            texCoordBuffer->buffer = byteBuffer;
            texCoordBuffer->vbo = nullptr;
            texCoordBuffer->stride = stride;
        }
    }
}

jvm::Ref<Model> GlModel::copyToTarget(bool shareAlpha, bool shareColors, bool shareNormals, jvm::Ref<GlModel> target, jvm::Ref<GlModel> scratch) {
    target->vertexCount = vertexCount;
    target->uniqueVertexCount = uniqueVertexCount;
    target->triangleCount = triangleCount;
    target->ambient = ambient;
    target->contrast = contrast;
    target->updateFlags = (int8_t)((shareAlpha && shareColors ? 0 : 2) | 0x1 | (shareNormals ? 0 : 4));
    if ((target->vertexX == nullptr) || (target->vertexX.length() < vertexCount)) {
        target->vertexX = jvm::JArray<int>(vertexCount + 100);
        target->vertexY = jvm::JArray<int>(vertexCount + 100);
        target->vertexZ = jvm::JArray<int>(vertexCount + 100);
    }
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        target->vertexX[i] = vertexX[i];
        target->vertexY[i] = vertexY[i];
        target->vertexZ[i] = vertexZ[i];
    }
    if (target->vertexBuffer == nullptr) {
        target->vertexBuffer = jvm::jnew<GlBuffer>();
    }
    target->vertexBuffer->valid = false;
    if (target->bounds == nullptr) {
        target->bounds = jvm::jnew<GlBoundingBox>();
    }
    target->bounds->valid = false;
    if (shareAlpha) {
        target->triangleAlpha = triangleAlpha;
    } else {
        if ((scratch->triangleAlpha == nullptr) || (scratch->triangleAlpha.length() < triangleCount)) {
            scratch->triangleAlpha = jvm::JArray<int8_t>(triangleCount + 100);
        }
        target->triangleAlpha = scratch->triangleAlpha;
        for (i = 0; i < triangleCount; i++) {
            target->triangleAlpha[i] = triangleAlpha[i];
        }
    }
    if (shareColors) {
        target->triangleColors = triangleColors;
    } else {
        if ((scratch->triangleColors == nullptr) || (scratch->triangleColors.length() < triangleCount)) {
            scratch->triangleColors = jvm::JArray<int16_t>(triangleCount + 100);
        }
        target->triangleColors = scratch->triangleColors;
        for (i = 0; i < triangleCount; i++) {
            target->triangleColors[i] = triangleColors[i];
        }
    }
    if (shareAlpha && shareColors) {
        target->colorBuffer = colorBuffer;
    } else {
        if (scratch->colorBuffer == nullptr) {
            scratch->colorBuffer = jvm::jnew<GlBuffer>();
        }
        target->colorBuffer = scratch->colorBuffer;
        target->colorBuffer->valid = false;
    }
    if (shareNormals || (normalX == nullptr)) {
        target->normalX = normalX;
        target->normalY = normalY;
        target->normalZ = normalZ;
        target->normalMagnitude = normalMagnitude;
        target->normalsBuffer = normalsBuffer;
    } else {
        if ((scratch->normalX == nullptr) || (scratch->normalX.length() < uniqueVertexCount)) {
            scratch->normalX = jvm::JArray<int16_t>(uniqueVertexCount + 100);
            scratch->normalY = jvm::JArray<int16_t>(uniqueVertexCount + 100);
            scratch->normalZ = jvm::JArray<int16_t>(uniqueVertexCount + 100);
            scratch->normalMagnitude = jvm::JArray<int16_t>(uniqueVertexCount + 100);
        }
        target->normalX = scratch->normalX;
        target->normalY = scratch->normalY;
        target->normalZ = scratch->normalZ;
        target->normalMagnitude = scratch->normalMagnitude;
        for (i = 0; i < uniqueVertexCount; i++) {
            target->normalX[i] = normalX[i];
            target->normalY[i] = normalY[i];
            target->normalZ[i] = normalZ[i];
            target->normalMagnitude[i] = normalMagnitude[i];
        }
        if (Preferences::highDetailLighting) {
            if (scratch->normalsBuffer == nullptr) {
                scratch->normalsBuffer = jvm::jnew<GlBuffer>();
            }
            target->normalsBuffer = scratch->normalsBuffer;
            target->normalsBuffer->valid = false;
        } else {
            target->normalsBuffer = nullptr;
        }
    }
    target->vertexS = vertexS;
    target->vertexT = vertexT;
    target->vertexBones = vertexBones;
    target->boneVertices = boneVertices;
    target->triangleVertexA = triangleVertexA;
    target->triangleVertexB = triangleVertexB;
    target->triangleVertexC = triangleVertexC;
    target->triangleTextures = triangleTextures;
    target->triangleBones = triangleBones;
    target->boneTriangles = boneTriangles;
    target->texCoordBuffer = texCoordBuffer;
    target->indexBuffer = indexBuffer;
    target->textureGroupOffsets = textureGroupOffsets;
    target->vertexLookup = vertexLookup;
    target->vertexOffsets = vertexOffsets;
    target->pickable = pickable;
    target->vertexSources = vertexSources;
    target->triangleSources = triangleSources;
    return target;
}

jvm::Ref<Entity> GlModel::createModel() {
    mergeable = false;
    if (recoloring != nullptr) {
        normalX = recoloring->recolorSrc;
        normalY = recoloring->recolorDst;
        normalZ = recoloring->retextureSrc;
        normalMagnitude = recoloring->retextureDst;
        recoloring = nullptr;
    }
    return jvm::Ref<Entity>(this);
}

int GlModel::getDiffuseIntensity() {
    return (int)contrast;
}

void GlModel::rotateCounterClockwiseAll() {
    if (normalX == nullptr) {
        rotateCounterClockwise();
        return;
    }
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        int temp = vertexX[i];
        vertexX[i] = vertexZ[i];
        vertexZ[i] = -temp;
    }
    for (i = 0; i < uniqueVertexCount; i++) {
        int16_t tempN = normalX[i];
        normalX[i] = normalZ[i];
        normalZ[i] = (int16_t)(-tempN);
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
    if (normalsBuffer != nullptr) {
        normalsBuffer->valid = false;
    }
}

jvm::Ref<GlModel> GlModel::deepCopy(bool shareXZ, bool shareY, bool shareColors, bool shareAlpha, bool shareNormals, bool shareNormalsValid, bool shareColorBuffer, bool shareTriangles, bool shareTextures) {
    jvm::Ref<GlModel> model = jvm::jnew<GlModel>();
    model->vertexCount = vertexCount;
    model->uniqueVertexCount = uniqueVertexCount;
    model->triangleCount = triangleCount;
    if (shareXZ) {
        model->vertexX = vertexX;
        model->vertexZ = vertexZ;
    } else {
        model->vertexX = ArrayUtils::copyOfNullable(vertexX);
        model->vertexZ = ArrayUtils::copyOfNullable(vertexZ);
    }
    if (shareY) {
        model->vertexY = vertexY;
    } else {
        model->vertexY = ArrayUtils::copyOfNullable(vertexY);
    }
    if (shareXZ && shareY) {
        model->vertexBuffer = vertexBuffer;
        model->bounds = bounds;
    } else {
        model->vertexBuffer = jvm::jnew<GlBuffer>();
        model->bounds = jvm::jnew<GlBoundingBox>();
    }
    if (shareColors) {
        model->triangleColors = triangleColors;
    } else {
        model->triangleColors = ArrayUtils::copyOfNullable(triangleColors);
    }
    model->triangleAlpha = triangleAlpha;
    if (shareColors && shareAlpha && ((shareColorBuffer && shareNormals) || Preferences::highDetailLighting)) {
        model->colorBuffer = colorBuffer;
    } else {
        model->colorBuffer = jvm::jnew<GlBuffer>();
    }
    if (shareNormals) {
        model->normalX = normalX;
        model->normalY = normalY;
        model->normalZ = normalZ;
        model->normalMagnitude = normalMagnitude;
    } else {
        model->normalX = ArrayUtils::copyOfNullable(normalX);
        model->normalY = ArrayUtils::copyOfNullable(normalY);
        model->normalZ = ArrayUtils::copyOfNullable(normalZ);
        model->normalMagnitude = ArrayUtils::copyOfNullable(normalMagnitude);
    }
    if (!Preferences::highDetailLighting) {
        model->normalsBuffer = nullptr;
    } else if (shareNormals && shareNormalsValid && shareColorBuffer) {
        model->normalsBuffer = normalsBuffer;
    } else {
        model->normalsBuffer = jvm::jnew<GlBuffer>();
    }
    model->vertexS = vertexS;
    model->vertexT = vertexT;
    model->texCoordBuffer = texCoordBuffer;
    if (shareTriangles) {
        model->triangleVertexA = triangleVertexA;
        model->triangleVertexB = triangleVertexB;
        model->triangleVertexC = triangleVertexC;
        model->indexBuffer = indexBuffer;
    } else {
        model->triangleVertexA = ArrayUtils::copyOfNullable(triangleVertexA);
        model->triangleVertexB = ArrayUtils::copyOfNullable(triangleVertexB);
        model->triangleVertexC = ArrayUtils::copyOfNullable(triangleVertexC);
        model->indexBuffer = jvm::jnew<GlBuffer>();
    }
    if (shareTextures) {
        model->triangleTextures = triangleTextures;
    } else {
        model->triangleTextures = ArrayUtils::copyOfNullable(triangleTextures);
    }
    model->vertexBones = vertexBones;
    model->boneVertices = boneVertices;
    model->triangleBones = triangleBones;
    model->boneTriangles = boneTriangles;
    model->textureGroupOffsets = textureGroupOffsets;
    model->vertexLookup = vertexLookup;
    model->vertexOffsets = vertexOffsets;
    model->ambient = ambient;
    model->contrast = contrast;
    model->vertexSources = vertexSources;
    model->triangleSources = triangleSources;
    return model;
}

void GlModel::rotateCounterClockwise() {
    for (int i = 0; i < vertexCount; i++) {
        int temp = vertexX[i];
        vertexX[i] = vertexZ[i];
        vertexZ[i] = -temp;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

bool GlModel::pointWithinTriangle(int pointX, int pointY, int y0, int y1, int y2, int x0, int x1, int x2) {
    if (pointY < y0 && pointY < y1 && pointY < y2) {
        return false;
    } else if (pointY > y0 && pointY > y1 && pointY > y2) {
        return false;
    } else if (pointX < x0 && pointX < x1 && pointX < x2) {
        return false;
    } else {
        return (pointX <= x0) || (pointX <= x1) || (pointX <= x2);
    }
}

int GlModel::getLengthXZ() {
    if (!bounds->valid) {
        calculateBounds();
    }
    return (int)bounds->cylinderRadius;
}

void GlModel::transformBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed) {
    int labelCount = labels.length();
    int count = 0;
    int i = 0;
    int j = 0;
    int vertIdx = 0;
    int scaledX = 0;
    int scaledY = 0;
    int scaledZ = 0;
    if (transformType == 0) {
        scaledX = transformX << 4;
        scaledY = transformY << 4;
        scaledZ = transformZ << 4;
        count = 0;
        originX = 0;
        originY = 0;
        originZ = 0;
        for (i = 0; i < labelCount; i++) {
            int label = labels[i];
            if (label < boneVertices.length()) {
                jvm::JArray<int> boneVerts = boneVertices[label];
                for (j = 0; j < boneVerts.length(); j++) {
                    vertIdx = boneVerts[j];
                    originX += vertexX[vertIdx];
                    originY += vertexY[vertIdx];
                    originZ += vertexZ[vertIdx];
                    count++;
                }
            }
        }
        if (count > 0) {
            originX = jvm::idiv(originX, count) + scaledX;
            originY = jvm::idiv(originY, count) + scaledY;
            originZ = jvm::idiv(originZ, count) + scaledZ;
        } else {
            originX = scaledX;
            originY = scaledY;
            originZ = scaledZ;
        }
        return;
    }
    jvm::JArray<int> verts;
    int k = 0;
    if (transformType == 1) {
        scaledX = transformX << 4;
        scaledY = transformY << 4;
        scaledZ = transformZ << 4;
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneVertices.length()) {
                verts = boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    vertexX[j] += scaledX;
                    vertexY[j] += scaledY;
                    vertexZ[j] += scaledZ;
                }
            }
        }
        return;
    }
    int cosAngle = 0;
    int temp = 0;
    int lookupIdx = 0;
    if (transformType == 2) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneVertices.length()) {
                verts = boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    vertexX[j] -= originX;
                    vertexY[j] -= originY;
                    vertexZ[j] -= originZ;
                    if (transformZ != 0) {
                        vertIdx = MathUtils::sin[transformZ];
                        cosAngle = MathUtils::cos[transformZ];
                        temp = (vertexY[j] * vertIdx + vertexX[j] * cosAngle + 32767) >> 16;
                        vertexY[j] = (vertexY[j] * cosAngle + 32767 - vertexX[j] * vertIdx) >> 16;
                        vertexX[j] = temp;
                    }
                    if (transformX != 0) {
                        vertIdx = MathUtils::sin[transformX];
                        cosAngle = MathUtils::cos[transformX];
                        temp = (vertexY[j] * cosAngle + 32767 - vertexZ[j] * vertIdx) >> 16;
                        vertexZ[j] = (vertexY[j] * vertIdx + vertexZ[j] * cosAngle + 32767) >> 16;
                        vertexY[j] = temp;
                    }
                    if (transformY != 0) {
                        vertIdx = MathUtils::sin[transformY];
                        cosAngle = MathUtils::cos[transformY];
                        temp = (vertexZ[j] * vertIdx + vertexX[j] * cosAngle + 32767) >> 16;
                        vertexZ[j] = (vertexZ[j] * cosAngle + 32767 - vertexX[j] * vertIdx) >> 16;
                        vertexX[j] = temp;
                    }
                    vertexX[j] += originX;
                    vertexY[j] += originY;
                    vertexZ[j] += originZ;
                }
            }
        }
        if (delayed && normalX != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < boneVertices.length()) {
                    verts = boneVertices[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        vertIdx = vertexOffsets[j];
                        cosAngle = vertexOffsets[j + 1];
                        for (temp = vertIdx; temp < cosAngle; temp++) {
                            lookupIdx = vertexLookup[temp] - 1;
                            if (lookupIdx == -1) {
                                break;
                            }
                            int sinAngle = 0;
                            int cosAngle2 = 0;
                            int rotResult = 0;
                            if (transformZ != 0) {
                                sinAngle = MathUtils::sin[transformZ];
                                cosAngle2 = MathUtils::cos[transformZ];
                                rotResult = (normalY[lookupIdx] * sinAngle + normalX[lookupIdx] * cosAngle2 + 32767) >> 16;
                                normalY[lookupIdx] = (int16_t)((normalY[lookupIdx] * cosAngle2 + 32767 - normalX[lookupIdx] * sinAngle) >> 16);
                                normalX[lookupIdx] = (int16_t)rotResult;
                            }
                            if (transformX != 0) {
                                sinAngle = MathUtils::sin[transformX];
                                cosAngle2 = MathUtils::cos[transformX];
                                rotResult = (normalY[lookupIdx] * cosAngle2 + 32767 - normalZ[lookupIdx] * sinAngle) >> 16;
                                normalZ[lookupIdx] = (int16_t)((normalY[lookupIdx] * sinAngle + normalZ[lookupIdx] * cosAngle2 + 32767) >> 16);
                                normalY[lookupIdx] = (int16_t)rotResult;
                            }
                            if (transformY != 0) {
                                sinAngle = MathUtils::sin[transformY];
                                cosAngle2 = MathUtils::cos[transformY];
                                rotResult = (normalZ[lookupIdx] * sinAngle + normalX[lookupIdx] * cosAngle2 + 32767) >> 16;
                                normalZ[lookupIdx] = (int16_t)((normalZ[lookupIdx] * cosAngle2 + 32767 - normalX[lookupIdx] * sinAngle) >> 16);
                                normalX[lookupIdx] = (int16_t)rotResult;
                            }
                        }
                    }
                }
            }
            if (normalsBuffer != nullptr) {
                normalsBuffer->valid = false;
            }
        }
    } else if (transformType == 3) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneVertices.length()) {
                verts = boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    vertexX[j] -= originX;
                    vertexY[j] -= originY;
                    vertexZ[j] -= originZ;
                    vertexX[j] = (vertexX[j] * transformX) >> 7;
                    vertexY[j] = (vertexY[j] * transformY) >> 7;
                    vertexZ[j] = (vertexZ[j] * transformZ) >> 7;
                    vertexX[j] += originX;
                    vertexY[j] += originY;
                    vertexZ[j] += originZ;
                }
            }
        }
    } else if (transformType == 5) {
        if (boneTriangles != nullptr && triangleAlpha != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < boneTriangles.length()) {
                    verts = boneTriangles[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        vertIdx = (triangleAlpha[j] & 0xFF) + transformX * 8;
                        if (vertIdx < 0) {
                            vertIdx = 0;
                        } else if (vertIdx > 255) {
                            vertIdx = 255;
                        }
                        triangleAlpha[j] = (int8_t)vertIdx;
                    }
                    if (verts.length() > 0) {
                        colorBuffer->valid = false;
                    }
                }
            }
        }
    } else if (transformType == 7 && boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneTriangles.length()) {
                verts = boneTriangles[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    vertIdx = triangleColors[j] & 0xFFFF;
                    cosAngle = (vertIdx >> 10) & 0x3F;
                    temp = (vertIdx >> 7) & 0x7;
                    lookupIdx = vertIdx & 0x7F;
                    int newHue = (cosAngle + transformX) & 0x3F;
                    temp += transformY / 4;
                    if (temp < 0) {
                        temp = 0;
                    } else if (temp > 7) {
                        temp = 7;
                    }
                    lookupIdx += transformZ;
                    if (lookupIdx < 0) {
                        lookupIdx = 0;
                    } else if (lookupIdx > 127) {
                        lookupIdx = 127;
                    }
                    triangleColors[j] = (int16_t)((newHue << 10) | (temp << 7) | lookupIdx);
                }
                if (verts.length() > 0) {
                    colorBuffer->valid = false;
                }
            }
        }
    }
}

void GlModel::transformShadowBone(int transformType, int transformX, int transformY, int transformZ) {
    int i = 0;
    int sinAngle = 0;
    if (transformType == 0) {
        i = 0;
        originX = 0;
        originY = 0;
        originZ = 0;
        for (sinAngle = 0; sinAngle < vertexCount; sinAngle++) {
            originX += vertexX[sinAngle];
            originY += vertexY[sinAngle];
            originZ += vertexZ[sinAngle];
            i++;
        }
        if (i > 0) {
            originX = jvm::idiv(originX, i) + transformX;
            originY = jvm::idiv(originY, i) + transformY;
            originZ = jvm::idiv(originZ, i) + transformZ;
        } else {
            originX = transformX;
            originY = transformY;
            originZ = transformZ;
        }
    } else if (transformType == 1) {
        for (i = 0; i < vertexCount; i++) {
            vertexX[i] += transformX;
            vertexY[i] += transformY;
            vertexZ[i] += transformZ;
        }
    } else {
        int cosAngle = 0;
        int temp = 0;
        if (transformType == 2) {
            for (i = 0; i < vertexCount; i++) {
                vertexX[i] -= originX;
                vertexY[i] -= originY;
                vertexZ[i] -= originZ;
                if (transformZ != 0) {
                    sinAngle = MathUtils::sin[transformZ];
                    cosAngle = MathUtils::cos[transformZ];
                    temp = (vertexY[i] * sinAngle + vertexX[i] * cosAngle + 32767) >> 16;
                    vertexY[i] = (vertexY[i] * cosAngle + 32767 - vertexX[i] * sinAngle) >> 16;
                    vertexX[i] = temp;
                }
                if (transformX != 0) {
                    sinAngle = MathUtils::sin[transformX];
                    cosAngle = MathUtils::cos[transformX];
                    temp = (vertexY[i] * cosAngle + 32767 - vertexZ[i] * sinAngle) >> 16;
                    vertexZ[i] = (vertexY[i] * sinAngle + vertexZ[i] * cosAngle + 32767) >> 16;
                    vertexY[i] = temp;
                }
                if (transformY != 0) {
                    sinAngle = MathUtils::sin[transformY];
                    cosAngle = MathUtils::cos[transformY];
                    temp = (vertexZ[i] * sinAngle + vertexX[i] * cosAngle + 32767) >> 16;
                    vertexZ[i] = (vertexZ[i] * cosAngle + 32767 - vertexX[i] * sinAngle) >> 16;
                    vertexX[i] = temp;
                }
                vertexX[i] += originX;
                vertexY[i] += originY;
                vertexZ[i] += originZ;
            }
        } else if (transformType == 3) {
            for (i = 0; i < vertexCount; i++) {
                vertexX[i] -= originX;
                vertexY[i] -= originY;
                vertexZ[i] -= originZ;
                vertexX[i] = vertexX[i] * transformX / 128;
                vertexY[i] = vertexY[i] * transformY / 128;
                vertexZ[i] = vertexZ[i] * transformZ / 128;
                vertexX[i] += originX;
                vertexY[i] += originY;
                vertexZ[i] += originZ;
            }
        } else if (transformType == 5) {
            for (i = 0; i < triangleCount; i++) {
                sinAngle = (triangleAlpha[i] & 0xFF) + transformX * 8;
                if (sinAngle < 0) {
                    sinAngle = 0;
                } else if (sinAngle > 255) {
                    sinAngle = 255;
                }
                triangleAlpha[i] = (int8_t)sinAngle;
            }
            colorBuffer->valid = false;
        } else if (transformType == 7) {
            for (i = 0; i < triangleCount; i++) {
                sinAngle = triangleColors[i] & 0xFFFF;
                cosAngle = (sinAngle >> 10) & 0x3F;
                temp = (sinAngle >> 7) & 0x7;
                int lightness = sinAngle & 0x7F;
                int newHue = (cosAngle + transformX) & 0x3F;
                temp += transformY / 4;
                if (temp < 0) {
                    temp = 0;
                } else if (temp > 7) {
                    temp = 7;
                }
                lightness += transformZ;
                if (lightness < 0) {
                    lightness = 0;
                } else if (lightness > 127) {
                    lightness = 127;
                }
                triangleColors[i] = (int16_t)((newHue << 10) | (temp << 7) | lightness);
            }
            colorBuffer->valid = false;
        }
    }
}

int GlModel::getMinX() {
    if (!bounds->valid) {
        calculateBounds();
    }
    return (int)bounds->minX;
}

void GlModel::ensureBuffersAndDraw() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (triangleCount == 0) {
        return;
    }
    if (updateFlags != 0) {
        packInterleavedVertexData(true, !vertexBuffer->valid && (updateFlags & 0x1) != 0, !colorBuffer->valid && (updateFlags & 0x2) != 0, normalsBuffer != nullptr && !normalsBuffer->valid && (updateFlags & 0x4) != 0, false);
    }
    packInterleavedVertexData(false, !vertexBuffer->valid, !colorBuffer->valid, normalsBuffer != nullptr && !normalsBuffer->valid, !texCoordBuffer->valid);
    if (!indexBuffer->valid) {
        buildIndexBuffer();
    }
    if (deferredReleaseFlags != 0) {
        if ((deferredReleaseFlags & 0x1) != 0) {
            vertexX = nullptr;
            vertexY = nullptr;
            vertexZ = nullptr;
            vertexLookup = nullptr;
            vertexOffsets = nullptr;
        }
        if ((deferredReleaseFlags & 0x2) != 0) {
            triangleColors = nullptr;
            triangleAlpha = nullptr;
        }
        if ((deferredReleaseFlags & 0x4) != 0) {
            normalX = nullptr;
            normalY = nullptr;
            normalZ = nullptr;
            normalMagnitude = nullptr;
        }
        if ((deferredReleaseFlags & 0x8) != 0) {
            vertexS = nullptr;
            vertexT = nullptr;
        }
        if ((deferredReleaseFlags & 0x10) != 0) {
            triangleVertexA = nullptr;
            triangleVertexB = nullptr;
            triangleVertexC = nullptr;
        }
        deferredReleaseFlags = (int8_t)0;
    }
    jvm::Ref<GlVertexBufferObject> lastVbo = nullptr;
    if (vertexBuffer->vbo != nullptr) {
        vertexBuffer->vbo->bindArray();
        lastVbo = vertexBuffer->vbo;
        gl->glVertexPointer(3, 5126, vertexBuffer->stride, (int64_t)vertexBuffer->pointer);
    }
    if (colorBuffer->vbo != nullptr) {
        if (lastVbo != colorBuffer->vbo) {
            colorBuffer->vbo->bindArray();
            lastVbo = colorBuffer->vbo;
        }
        gl->glColorPointer(4, 5121, colorBuffer->stride, (int64_t)colorBuffer->pointer);
    }
    if (Preferences::highDetailLighting && normalsBuffer->vbo != nullptr) {
        if (lastVbo != normalsBuffer->vbo) {
            normalsBuffer->vbo->bindArray();
            lastVbo = normalsBuffer->vbo;
        }
        gl->glNormalPointer(5126, normalsBuffer->stride, (int64_t)normalsBuffer->pointer);
    }
    if (texCoordBuffer->vbo != nullptr) {
        if (lastVbo != texCoordBuffer->vbo) {
            texCoordBuffer->vbo->bindArray();
            lastVbo = texCoordBuffer->vbo;
        }
        gl->glTexCoordPointer(2, 5126, texCoordBuffer->stride, (int64_t)texCoordBuffer->pointer);
    }
    if (indexBuffer->vbo != nullptr) {
        indexBuffer->vbo->bindElementArray();
    }
    if ((vertexBuffer->vbo == nullptr) || (colorBuffer->vbo == nullptr) || (Preferences::highDetailLighting && normalsBuffer->vbo == nullptr) || (texCoordBuffer->vbo == nullptr)) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34962, 0);
        }
        if (vertexBuffer->vbo == nullptr) {
            vertexBuffer->buffer->position(vertexBuffer->pointer);
            gl->glVertexPointer(3, 5126, vertexBuffer->stride, jvm::Ref<jext::java_nio_Buffer>(vertexBuffer->buffer));
        }
        if (colorBuffer->vbo == nullptr) {
            colorBuffer->buffer->position(colorBuffer->pointer);
            gl->glColorPointer(4, 5121, colorBuffer->stride, jvm::Ref<jext::java_nio_Buffer>(colorBuffer->buffer));
        }
        if (Preferences::highDetailLighting && normalsBuffer->vbo == nullptr) {
            normalsBuffer->buffer->position(normalsBuffer->pointer);
            gl->glNormalPointer(5126, normalsBuffer->stride, jvm::Ref<jext::java_nio_Buffer>(normalsBuffer->buffer));
        }
        if (texCoordBuffer->vbo == nullptr) {
            texCoordBuffer->buffer->position(texCoordBuffer->pointer);
            gl->glTexCoordPointer(2, 5126, texCoordBuffer->stride, jvm::Ref<jext::java_nio_Buffer>(texCoordBuffer->buffer));
        }
    }
    if (indexBuffer->vbo == nullptr && GlRenderer::arbVboSupported) {
        gl->glBindBuffer(34963, 0);
    }
    int groupCount = textureGroupOffsets.length() - 1;
    for (int i = 0; i < groupCount; i++) {
        int startOffset = textureGroupOffsets[i];
        int endOffset = textureGroupOffsets[i + 1];
        int16_t texture = triangleTextures[startOffset];
        if (texture == -1) {
            GlRenderer::setTextureId(-1);
            MaterialManager::setMaterial(0, 0);
        } else {
            Rasteriser::textureProvider->bindTexture(texture & 0xFFFF);
        }
        if (indexBuffer->vbo == nullptr) {
            indexBuffer->buffer->position(startOffset * 12);
            gl->glDrawElements(4, (endOffset - startOffset) * 3, 5125, jvm::Ref<jext::java_nio_Buffer>(indexBuffer->buffer));
        } else {
            gl->glDrawElements(4, (endOffset - startOffset) * 3, 5125, startOffset * INT64_C(12));
        }
    }
}

void GlModel::resetAfterAnimation() {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] = (vertexX[i] + 7) >> 4;
        vertexY[i] = (vertexY[i] + 7) >> 4;
        vertexZ[i] = (vertexZ[i] + 7) >> 4;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

void GlModel::mirrorZ() {
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        vertexZ[i] = -vertexZ[i];
    }
    if (normalZ != nullptr) {
        for (i = 0; i < uniqueVertexCount; i++) {
            normalZ[i] = (int16_t)(-normalZ[i]);
        }
    }
    for (i = 0; i < triangleCount; i++) {
        int16_t temp = triangleVertexA[i];
        triangleVertexA[i] = triangleVertexC[i];
        triangleVertexC[i] = temp;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
    if (normalsBuffer != nullptr) {
        normalsBuffer->valid = false;
    }
    indexBuffer->valid = false;
}

void GlModel::rotateX(int angle) {
    int sinAngle = MathUtils::sin[angle];
    int cosAngle = MathUtils::cos[angle];
    for (int i = 0; i < vertexCount; i++) {
        int newY = (vertexY[i] * cosAngle - vertexZ[i] * sinAngle) >> 16;
        vertexZ[i] = (vertexY[i] * sinAngle + vertexZ[i] * cosAngle) >> 16;
        vertexY[i] = newY;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

void GlModel::rotate45Degrees() {
    if (normalX == nullptr) {
        rotateY(256);
        return;
    }
    int sinAngle = MathUtils::sin[256];
    int cosAngle = MathUtils::cos[256];
    int i = 0;
    int newX = 0;
    for (i = 0; i < vertexCount; i++) {
        newX = (vertexZ[i] * sinAngle + vertexX[i] * cosAngle) >> 16;
        vertexZ[i] = (vertexZ[i] * cosAngle - vertexX[i] * sinAngle) >> 16;
        vertexX[i] = newX;
    }
    for (i = 0; i < uniqueVertexCount; i++) {
        newX = (normalZ[i] * sinAngle + normalX[i] * cosAngle) >> 16;
        normalZ[i] = (int16_t)((normalZ[i] * cosAngle - normalX[i] * sinAngle) >> 16);
        normalX[i] = (int16_t)newX;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
    if (normalsBuffer != nullptr) {
        normalsBuffer->valid = false;
    }
}

jvm::Ref<SoftwareIndexedSprite> GlModel::projectShadow(jvm::Ref<SoftwareIndexedSprite> sprite) {
    if (uniqueVertexCount == 0) {
        return nullptr;
    }
    if (!bounds->valid) {
        calculateBounds();
    }
    int minX = 0;
    int maxX = 0;
    if (FogManager::lightX > 0) {
        minX = (bounds->minX - ((bounds->maxY * FogManager::lightX) >> 8)) >> 3;
        maxX = (bounds->maxX - ((bounds->minY * FogManager::lightX) >> 8)) >> 3;
    } else {
        minX = (bounds->minX - ((bounds->minY * FogManager::lightX) >> 8)) >> 3;
        maxX = (bounds->maxX - ((bounds->maxY * FogManager::lightX) >> 8)) >> 3;
    }
    int minZ = 0;
    int maxZ = 0;
    if (FogManager::lightZ > 0) {
        minZ = (bounds->minZ - ((bounds->maxY * FogManager::lightZ) >> 8)) >> 3;
        maxZ = (bounds->maxZ - ((bounds->minY * FogManager::lightZ) >> 8)) >> 3;
    } else {
        minZ = (bounds->minZ - ((bounds->minY * FogManager::lightZ) >> 8)) >> 3;
        maxZ = (bounds->maxZ - ((bounds->maxY * FogManager::lightZ) >> 8)) >> 3;
    }
    int width = maxX + 1 - minX;
    int height = maxZ + 1 - minZ;
    jvm::Ref<SoftwareIndexedSprite> shadow;
    if ((sprite == nullptr) || (sprite->pixels.length() < width * height)) {
        shadow = jvm::jnew<SoftwareIndexedSprite>(width, height, 0);
    } else {
        shadow = sprite;
        sprite->innerWidth = sprite->width = width;
        sprite->innerHeight = sprite->height = height;
        sprite->clear();
    }
    shadow->xOffset = minX;
    shadow->yOffset = minZ;
    if (pickVertexScreenX.length() < uniqueVertexCount) {
        pickVertexScreenX = jvm::JArray<int>(uniqueVertexCount);
        pickVertexScreenY = jvm::JArray<int>(uniqueVertexCount);
    }
    int i = 0;
    int endOff = 0;
    int oi = 0;
    int uniqueIdx = 0;
    for (i = 0; i < vertexCount; i++) {
        int projX = ((vertexX[i] - ((vertexY[i] * FogManager::lightX) >> 8)) >> 3) - minX;
        int projZ = ((vertexZ[i] - ((vertexY[i] * FogManager::lightZ) >> 8)) >> 3) - minZ;
        int startOff = vertexOffsets[i];
        endOff = vertexOffsets[i + 1];
        for (oi = startOff; oi < endOff; oi++) {
            uniqueIdx = vertexLookup[oi] - 1;
            if (uniqueIdx == -1) {
                break;
            }
            pickVertexScreenX[uniqueIdx] = projX;
            pickVertexScreenY[uniqueIdx] = projZ;
        }
    }
    for (i = 0; i < triangleCount; i++) {
        if (triangleAlpha[i] <= 128) {
            int16_t triA = triangleVertexA[i];
            int16_t triB = triangleVertexB[i];
            int16_t triC = triangleVertexC[i];
            endOff = pickVertexScreenX[triA];
            oi = pickVertexScreenX[triB];
            uniqueIdx = pickVertexScreenX[triC];
            int zA = pickVertexScreenY[triA];
            int zB = pickVertexScreenY[triB];
            int zC = pickVertexScreenY[triC];
            if ((endOff - oi) * (zB - zC) - (zB - zA) * (uniqueIdx - oi) > 0) {
                Rasteriser::fillSpriteTriangle(shadow->pixels, zA, zB, zC, endOff, oi, uniqueIdx, width);
            }
        }
    }
    return shadow;
}

void GlModel::rotateClockwise() {
    for (int i = 0; i < vertexCount; i++) {
        int temp = vertexZ[i];
        vertexZ[i] = vertexX[i];
        vertexX[i] = -temp;
    }
    bounds->valid = false;
    vertexBuffer->valid = false;
}

// static initializers, in Java's textual order
void GlModel::clinit() {
    tempBuffer = jvm::jnew<Buffer>(10000);
    entityCopyScratch = jvm::jnew<GlModel>();
    entityCopyTarget = jvm::jnew<GlModel>();
    animCopyScratch = jvm::jnew<GlModel>();
    animCopyTarget = jvm::jnew<GlModel>();
    locCopyScratch = jvm::jnew<GlModel>();
    locCopyTarget = jvm::jnew<GlModel>();
    pickVertexScreenY = jvm::JArray<int>(1);
    pickVertexScreenX = jvm::JArray<int>(1);
}

} // namespace rt4
