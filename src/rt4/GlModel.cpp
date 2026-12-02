// rt4/GlModel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- GlModel ---------------------------------------------------------------

jboolean GlModel::arbVboSupported;
jvm::Ref<Buffer> GlModel::tempBuffer;
jvm::Ref<GlModel> GlModel::entityCopyScratch;
jvm::Ref<GlModel> GlModel::entityCopyTarget;
jvm::Ref<GlModel> GlModel::animCopyScratch;
jvm::Ref<GlModel> GlModel::animCopyTarget;
jvm::Ref<GlModel> GlModel::locCopyScratch;
jvm::Ref<GlModel> GlModel::locCopyTarget;
jvm::JArray<jint> GlModel::pickVertexScreenY;
jvm::JArray<jint> GlModel::pickVertexScreenX;
jboolean GlModel::originValid = false;
jfloat GlModel::sphericalU;
jvm::JArray<jlong> GlModel::aLongArray10;
jvm::Ref<jext::java_nio_ByteBuffer> GlModel::aByteBuffer9;
jfloat GlModel::planarV;
jint GlModel::originX;
jfloat GlModel::sphericalV;
jint GlModel::originZ;
jfloat GlModel::cylindricalU;
jfloat GlModel::planarU;
jint GlModel::originY;
jfloat GlModel::cylindricalV;
jint GlModel::pickScreenX = 0;

// client!td.<init> ()V
GlModel::GlModel() {
}

// client!td.<init> (Lclient!gb;IIZ)V
GlModel::GlModel(jvm::Ref<RawModel> model, jint ambience, jint contrast, jboolean sortByPriority) {
    jvm::JArray<jint> triOrder = jvm::JArray<jint>(model->triangleCount);
    this->vertexOffsets = jvm::JArray<jint>(model->vertexCount + 1);
    for (jint i = 0; i < model->triangleCount; i++) {
        if (((model->triangleInfo == nullptr) || (model->triangleInfo[i] != 2)) && ((model->triangleTextures == nullptr) || (model->triangleTextures[i] == -1) || !Rasteriser::textureProvider->isTextureFlipped(model->triangleTextures[i] & 0xFFFF))) {
            triOrder[this->triangleCount++] = i;
            this->vertexOffsets[model->triangleVertexA[i]]++;
            this->vertexOffsets[model->triangleVertexB[i]]++;
            this->vertexOffsets[model->triangleVertexC[i]]++;
        }
    }
    jvm::JArray<jlong> sortKeys = jvm::JArray<jlong>(this->triangleCount);
    jint j = 0;
    jint k = 0;
    jint sortKey = 0;
    jint offset = 0;
    for (j = 0; j < this->triangleCount; j++) {
        k = triOrder[j];
        sortKey = 0;
        jbyte texGroup = (jbyte)0;
        jint materialType = 0;
        jint animationType = 0;
        jshort texture = (jshort)-1;
        if (model->triangleTextures != nullptr) {
            texture = model->triangleTextures[k];
            if (texture != -1) {
                materialType = Rasteriser::textureProvider->getMaterialType(texture & 0xFFFF);
                animationType = Rasteriser::textureProvider->getAnimationType(texture & 0xFFFF);
            }
        }
        jboolean hasTransparency = (model->triangleAlpha != nullptr && model->triangleAlpha[k] != 0) || (texture != -1 && !Rasteriser::textureProvider->isOpaque(texture & 0xFFFF));
        if ((sortByPriority || hasTransparency) && model->trianglePriorities != nullptr) {
            sortKey += model->trianglePriorities[k] << 17;
        }
        if (hasTransparency) {
            sortKey += 65536;
        }
        sortKey += (materialType & 0xFF) << 8;
        sortKey += animationType & 0xFF;
        offset = texGroup + ((texture & 0xFFFF) << 16);
        jint packedIdx = offset + (j & 0xFFFF);
        sortKeys[j] = ((jlong)sortKey << 32) + (jlong)packedIdx;
    }
    ArrayUtils::sort(sortKeys, triOrder);
    this->vertexCount = model->vertexCount;
    this->vertexX = model->vertexX;
    this->vertexY = model->vertexY;
    this->vertexZ = model->vertexZ;
    this->vertexBones = model->vertexBones;
    this->vertexSources = model->vertexSources;
    j = this->triangleCount * 3;
    this->normalX = jvm::JArray<jshort>(j);
    this->normalY = jvm::JArray<jshort>(j);
    this->normalZ = jvm::JArray<jshort>(j);
    this->normalMagnitude = jvm::JArray<jshort>(j);
    this->vertexS = jvm::JArray<jfloat>(j);
    this->vertexT = jvm::JArray<jfloat>(j);
    this->triangleColors = jvm::JArray<jshort>(this->triangleCount);
    this->triangleAlpha = jvm::JArray<jbyte>(this->triangleCount);
    this->triangleVertexA = jvm::JArray<jshort>(this->triangleCount);
    this->triangleVertexB = jvm::JArray<jshort>(this->triangleCount);
    this->triangleVertexC = jvm::JArray<jshort>(this->triangleCount);
    this->triangleTextures = jvm::JArray<jshort>(this->triangleCount);
    if (model->triangleBones != nullptr) {
        this->triangleBones = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (model->triangleSources != nullptr) {
        this->triangleSources = jvm::JArray<jshort>(this->triangleCount);
    }
    this->bounds = jvm::jnew<GlBoundingBox>();
    this->vertexBuffer = jvm::jnew<GlBuffer>();
    this->colorBuffer = jvm::jnew<GlBuffer>();
    if (Preferences::highDetailLighting) {
        this->normalsBuffer = jvm::jnew<GlBuffer>();
    }
    this->texCoordBuffer = jvm::jnew<GlBuffer>();
    this->indexBuffer = jvm::jnew<GlBuffer>();
    this->ambient = (jshort)ambience;
    this->contrast = (jshort)contrast;
    this->vertexLookup = jvm::JArray<jshort>(j);
    GlModel::aLongArray10 = jvm::JArray<jlong>(j);
    k = 0;
    for (sortKey = 0; sortKey < model->vertexCount; sortKey++) {
        offset = this->vertexOffsets[sortKey];
        this->vertexOffsets[sortKey] = k;
        k += offset;
    }
    this->vertexOffsets[model->vertexCount] = k;
    jvm::JArray<jint> centerX = nullptr;
    jvm::JArray<jint> centerY = nullptr;
    jvm::JArray<jint> centerZ = nullptr;
    jvm::JArray<jvm::JArray<jfloat> > matrices = nullptr;
    jint vz = 0;
    jint n = 0;
    jfloat scaleU = 0;
    jfloat scaleW = 0;
    jfloat scaleV = 0;
    if (model->triangleTextureIndex != nullptr) {
        n = model->texturedCount;
        jvm::JArray<jint> minBoundsX = jvm::JArray<jint>(n);
        jvm::JArray<jint> maxBoundsX = jvm::JArray<jint>(n);
        jvm::JArray<jint> minBoundsY = jvm::JArray<jint>(n);
        jvm::JArray<jint> maxBoundsY = jvm::JArray<jint>(n);
        jvm::JArray<jint> minBoundsZ = jvm::JArray<jint>(n);
        jvm::JArray<jint> maxBoundsZ = jvm::JArray<jint>(n);
        jint m = 0;
        for (m = 0; m < n; m++) {
            minBoundsX[m] = 2147483647;
            maxBoundsX[m] = -2147483647;
            minBoundsY[m] = 2147483647;
            maxBoundsY[m] = -2147483647;
            minBoundsZ[m] = 2147483647;
            maxBoundsZ[m] = -2147483647;
        }
        for (m = 0; m < this->triangleCount; m++) {
            jint origTriIdx = triOrder[m];
            if (model->triangleTextureIndex[origTriIdx] != -1) {
                jint texGroupIdx = model->triangleTextureIndex[origTriIdx] & 0xFF;
                for (jint v = 0; v < 3; v++) {
                    jint vertIdx = 0;
                    if (v == 0) {
                        vertIdx = model->triangleVertexA[origTriIdx];
                    } else if (v == 1) {
                        vertIdx = model->triangleVertexB[origTriIdx];
                    } else {
                        vertIdx = model->triangleVertexC[origTriIdx];
                    }
                    jint vx = model->vertexX[vertIdx];
                    jint vy = model->vertexY[vertIdx];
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
        centerX = jvm::JArray<jint>(n);
        centerY = jvm::JArray<jint>(n);
        centerZ = jvm::JArray<jint>(n);
        matrices = jvm::JArray<jvm::JArray<jfloat> >(n);
        for (m = 0; m < n; m++) {
            jbyte textureType = model->textureTypes[m];
            if (textureType > 0) {
                centerX[m] = (minBoundsX[m] + maxBoundsX[m]) / 2;
                centerY[m] = (minBoundsY[m] + maxBoundsY[m]) / 2;
                centerZ[m] = (minBoundsZ[m] + maxBoundsZ[m]) / 2;
                if (textureType == 1) {
                    jshort scaleXRaw = model->texturesScaleX[m];
                    if (scaleXRaw == 0) {
                        scaleU = 1.0f;
                        scaleV = 1.0f;
                    } else if (scaleXRaw > 0) {
                        scaleU = 1.0f;
                        scaleV = (jfloat)scaleXRaw / 1024.0f;
                    } else {
                        scaleV = 1.0f;
                        scaleU = (jfloat)(-scaleXRaw) / 1024.0f;
                    }
                    scaleW = 64.0f / (jfloat)(model->texturesScaleY[m] & 0xFFFF);
                } else if (textureType == 2) {
                    scaleU = 64.0f / (jfloat)(model->texturesScaleX[m] & 0xFFFF);
                    scaleW = 64.0f / (jfloat)(model->texturesScaleY[m] & 0xFFFF);
                    scaleV = 64.0f / (jfloat)(model->texturesScaleZ[m] & 0xFFFF);
                } else {
                    scaleU = (jfloat)model->texturesScaleX[m] / 1024.0f;
                    scaleW = (jfloat)model->texturesScaleY[m] / 1024.0f;
                    scaleV = (jfloat)model->texturesScaleZ[m] / 1024.0f;
                }
                matrices[m] = GlModel::buildTextureTransformMatrix((jint)model->textureFacesP[m], (jint)model->textureFacesM[m], (jint)model->textureFacesN[m], model->textureRotationY[m] & 0xFF, scaleU, scaleW, scaleV);
            }
        }
    }
    jint color = 0;
    jshort tex = 0;
    for (n = 0; n < this->triangleCount; n++) {
        jint origIdx = triOrder[n];
        color = model->triangleColors[origIdx] & 0xFFFF;
        if (model->triangleTextures == nullptr) {
            tex = (jshort)-1;
        } else {
            tex = model->triangleTextures[origIdx];
        }
        jint texIdx = 0;
        if (model->triangleTextureIndex == nullptr) {
            texIdx = -1;
        } else {
            texIdx = (jint)model->triangleTextureIndex[origIdx];
        }
        jint alpha = 0;
        if (model->triangleAlpha == nullptr) {
            alpha = 0;
        } else {
            alpha = model->triangleAlpha[origIdx] & 0xFF;
        }
        jfloat uA = 0.0f;
        jfloat vA = 0.0f;
        jfloat uB = 0.0f;
        scaleU = 0.0f;
        scaleW = 0.0f;
        scaleV = 0.0f;
        jbyte wrapB = (jbyte)0;
        jbyte wrapC = (jbyte)0;
        vz = 0;
        jbyte texType = 0;
        jint vertC = 0;
        jint cy = 0;
        if (tex != -1) {
            if (texIdx == -1) {
                uA = 0.0f;
                vA = 1.0f;
                uB = 1.0f;
                scaleU = 1.0f;
                wrapB = (jbyte)1;
                scaleW = 0.0f;
                scaleV = 0.0f;
                wrapC = (jbyte)2;
            } else {
                texIdx &= 0xFF;
                texType = model->textureTypes[texIdx];
                jint vertA = 0;
                jint vertB = 0;
                jfloat pz = 0;
                jfloat edgeAx = 0;
                jfloat edgeAy = 0;
                jfloat dBz = 0;
                jfloat dCx = 0;
                jfloat dCy = 0;
                jfloat dCz = 0;
                jfloat crossX = 0;
                jfloat crossY = 0;
                if (texType == 0) {
                    vertA = model->triangleVertexA[origIdx];
                    vertB = model->triangleVertexB[origIdx];
                    vertC = model->triangleVertexC[origIdx];
                    jshort faceP = model->textureFacesP[texIdx];
                    jshort faceM = model->textureFacesM[texIdx];
                    jshort faceN = model->textureFacesN[texIdx];
                    jfloat px = (jfloat)model->vertexX[faceP];
                    jfloat py = (jfloat)model->vertexY[faceP];
                    pz = (jfloat)model->vertexZ[faceP];
                    edgeAx = (jfloat)model->vertexX[faceM] - px;
                    edgeAy = (jfloat)model->vertexY[faceM] - py;
                    jfloat edgeAz = (jfloat)model->vertexZ[faceM] - pz;
                    jfloat edgeBx = (jfloat)model->vertexX[faceN] - px;
                    jfloat edgeBy = (jfloat)model->vertexY[faceN] - py;
                    jfloat edgeBz = (jfloat)model->vertexZ[faceN] - pz;
                    jfloat dAx = (jfloat)model->vertexX[vertA] - px;
                    jfloat dAy = (jfloat)model->vertexY[vertA] - py;
                    jfloat dAz = (jfloat)model->vertexZ[vertA] - pz;
                    jfloat dBx = (jfloat)model->vertexX[vertB] - px;
                    jfloat dBy = (jfloat)model->vertexY[vertB] - py;
                    dBz = (jfloat)model->vertexZ[vertB] - pz;
                    dCx = (jfloat)model->vertexX[vertC] - px;
                    dCy = (jfloat)model->vertexY[vertC] - py;
                    dCz = (jfloat)model->vertexZ[vertC] - pz;
                    crossX = edgeAy * edgeBz - edgeAz * edgeBy;
                    crossY = edgeAz * edgeBx - edgeAx * edgeBz;
                    jfloat crossZ = edgeAx * edgeBy - edgeAy * edgeBx;
                    jfloat invRowX = edgeBy * crossZ - edgeBz * crossY;
                    jfloat invRowY = edgeBz * crossX - edgeBx * crossZ;
                    jfloat invRowZ = edgeBx * crossY - edgeBy * crossX;
                    jfloat invDet = 1.0f / (invRowX * edgeAx + invRowY * edgeAy + invRowZ * edgeAz);
                    uA = (invRowX * dAx + invRowY * dAy + invRowZ * dAz) * invDet;
                    uB = (invRowX * dBx + invRowY * dBy + invRowZ * dBz) * invDet;
                    scaleW = (invRowX * dCx + invRowY * dCy + invRowZ * dCz) * invDet;
                    jfloat invRow2X = edgeAy * crossZ - edgeAz * crossY;
                    jfloat invRow2Y = edgeAz * crossX - edgeAx * crossZ;
                    jfloat invRow2Z = edgeAx * crossY - edgeAy * crossX;
                    jfloat invDet2 = 1.0f / (invRow2X * edgeBx + invRow2Y * edgeBy + invRow2Z * edgeBz);
                    vA = (invRow2X * dAx + invRow2Y * dAy + invRow2Z * dAz) * invDet2;
                    scaleU = (invRow2X * dBx + invRow2Y * dBy + invRow2Z * dBz) * invDet2;
                    scaleV = (invRow2X * dCx + invRow2Y * dCy + invRow2Z * dCz) * invDet2;
                } else {
                    vertA = model->triangleVertexA[origIdx];
                    vertB = model->triangleVertexB[origIdx];
                    vertC = model->triangleVertexC[origIdx];
                    jint cx = centerX[texIdx];
                    cy = centerY[texIdx];
                    jint cz = centerZ[texIdx];
                    jvm::JArray<jfloat> matrix = matrices[texIdx];
                    jbyte direction = model->textureDirection[texIdx];
                    pz = (jfloat)model->textureSpeed[texIdx] / 256.0f;
                    if (texType == 1) {
                        edgeAx = (jfloat)(model->texturesScaleZ[texIdx] & 0xFFFF) / 1024.0f;
                        GlModel::calculateCylindricalUV(model->vertexX[vertA], model->vertexY[vertA], model->vertexZ[vertA], cx, cy, cz, matrix, edgeAx, (jint)direction, pz);
                        uA = GlModel::cylindricalU;
                        vA = GlModel::cylindricalV;
                        GlModel::calculateCylindricalUV(model->vertexX[vertB], model->vertexY[vertB], model->vertexZ[vertB], cx, cy, cz, matrix, edgeAx, (jint)direction, pz);
                        uB = GlModel::cylindricalU;
                        scaleU = GlModel::cylindricalV;
                        GlModel::calculateCylindricalUV(model->vertexX[vertC], model->vertexY[vertC], model->vertexZ[vertC], cx, cy, cz, matrix, edgeAx, (jint)direction, pz);
                        scaleW = GlModel::cylindricalU;
                        scaleV = GlModel::cylindricalV;
                        edgeAy = edgeAx / 2.0f;
                        if ((direction & 0x1) == 0) {
                            if (uB - uA > edgeAy) {
                                uB -= edgeAx;
                                wrapB = (jbyte)1;
                            } else if (uA - uB > edgeAy) {
                                uB += edgeAx;
                                wrapB = (jbyte)2;
                            }
                            if (scaleW - uA > edgeAy) {
                                scaleW -= edgeAx;
                                wrapC = (jbyte)1;
                            } else if (uA - scaleW > edgeAy) {
                                scaleW += edgeAx;
                                wrapC = (jbyte)2;
                            }
                        } else {
                            if (scaleU - vA > edgeAy) {
                                scaleU -= edgeAx;
                                wrapB = (jbyte)1;
                            } else if (vA - scaleU > edgeAy) {
                                scaleU += edgeAx;
                                wrapB = (jbyte)2;
                            }
                            if (scaleV - vA > edgeAy) {
                                scaleV -= edgeAx;
                                wrapC = (jbyte)1;
                            } else if (vA - scaleV > edgeAy) {
                                scaleV += edgeAx;
                                wrapC = (jbyte)2;
                            }
                        }
                    } else if (texType == 2) {
                        edgeAx = (jfloat)model->textureTransU[texIdx] / 256.0f;
                        edgeAy = (jfloat)model->textureTransV[texIdx] / 256.0f;
                        jint abx = model->vertexX[vertB] - model->vertexX[vertA];
                        jint aby = model->vertexY[vertB] - model->vertexY[vertA];
                        jint abz = model->vertexZ[vertB] - model->vertexZ[vertA];
                        jint acx = model->vertexX[vertC] - model->vertexX[vertA];
                        jint acy = model->vertexY[vertC] - model->vertexY[vertA];
                        jint acz = model->vertexZ[vertC] - model->vertexZ[vertA];
                        jint normalX = aby * acz - acy * abz;
                        jint normalY = abz * acx - acz * abx;
                        jint normalZ = abx * acy - acx * aby;
                        dBz = 64.0f / (jfloat)(model->texturesScaleX[texIdx] & 0xFFFF);
                        dCx = 64.0f / (jfloat)(model->texturesScaleY[texIdx] & 0xFFFF);
                        dCy = 64.0f / (jfloat)(model->texturesScaleZ[texIdx] & 0xFFFF);
                        dCz = ((jfloat)normalX * matrix[0] + (jfloat)normalY * matrix[1] + (jfloat)normalZ * matrix[2]) / dBz;
                        crossX = ((jfloat)normalX * matrix[3] + (jfloat)normalY * matrix[4] + (jfloat)normalZ * matrix[5]) / dCx;
                        crossY = ((jfloat)normalX * matrix[6] + (jfloat)normalY * matrix[7] + (jfloat)normalZ * matrix[8]) / dCy;
                        vz = GlModel::getDominantAxis(dCz, crossX, crossY);
                        GlModel::calculatePlanarUV(model->vertexX[vertA], model->vertexY[vertA], model->vertexZ[vertA], cx, cy, cz, vz, matrix, (jint)direction, pz, edgeAx, edgeAy);
                        uA = GlModel::planarU;
                        vA = GlModel::planarV;
                        GlModel::calculatePlanarUV(model->vertexX[vertB], model->vertexY[vertB], model->vertexZ[vertB], cx, cy, cz, vz, matrix, (jint)direction, pz, edgeAx, edgeAy);
                        uB = GlModel::planarU;
                        scaleU = GlModel::planarV;
                        GlModel::calculatePlanarUV(model->vertexX[vertC], model->vertexY[vertC], model->vertexZ[vertC], cx, cy, cz, vz, matrix, (jint)direction, pz, edgeAx, edgeAy);
                        scaleW = GlModel::planarU;
                        scaleV = GlModel::planarV;
                    } else if (texType == 3) {
                        GlModel::calculateSphericalUV(model->vertexX[vertA], model->vertexY[vertA], model->vertexZ[vertA], cx, cy, cz, matrix, (jint)direction, pz);
                        uA = GlModel::sphericalU;
                        vA = GlModel::sphericalV;
                        GlModel::calculateSphericalUV(model->vertexX[vertB], model->vertexY[vertB], model->vertexZ[vertB], cx, cy, cz, matrix, (jint)direction, pz);
                        uB = GlModel::sphericalU;
                        scaleU = GlModel::sphericalV;
                        GlModel::calculateSphericalUV(model->vertexX[vertC], model->vertexY[vertC], model->vertexZ[vertC], cx, cy, cz, matrix, (jint)direction, pz);
                        scaleW = GlModel::sphericalU;
                        scaleV = GlModel::sphericalV;
                        if ((direction & 0x1) == 0) {
                            if (uB - uA > 0.5f) {
                                uB--;
                                wrapB = (jbyte)1;
                            } else if (uA - uB > 0.5f) {
                                uB++;
                                wrapB = (jbyte)2;
                            }
                            if (scaleW - uA > 0.5f) {
                                scaleW--;
                                wrapC = (jbyte)1;
                            } else if (uA - scaleW > 0.5f) {
                                scaleW++;
                                wrapC = (jbyte)2;
                            }
                        } else {
                            if (scaleU - vA > 0.5f) {
                                scaleU--;
                                wrapB = (jbyte)1;
                            } else if (vA - scaleU > 0.5f) {
                                scaleU++;
                                wrapB = (jbyte)2;
                            }
                            if (scaleV - vA > 0.5f) {
                                scaleV--;
                                wrapC = (jbyte)1;
                            } else if (vA - scaleV > 0.5f) {
                                scaleV++;
                                wrapC = (jbyte)2;
                            }
                        }
                    }
                }
            }
        }
        model->calculateNormals();
        if (model->triangleInfo == nullptr) {
            texType = (jbyte)0;
        } else {
            texType = model->triangleInfo[origIdx];
        }
        if (texType == 0) {
            jlong normalKey = (jlong)(texIdx << 2) + (((jlong)(vz << 24) + (jlong)(color << 8) + (jlong)alpha) << 32);
            vertC = model->triangleVertexA[origIdx];
            jvm::Ref<VertexNormal> normalA = model->vertexNormals[vertC];
            this->triangleVertexA[n] = this->findOrCreateVertex(model, vertC, normalKey, normalA->x, normalA->y, normalA->z, normalA->magnitude, uA, vA);
            cy = model->triangleVertexB[origIdx];
            jvm::Ref<VertexNormal> normalB = model->vertexNormals[cy];
            this->triangleVertexB[n] = this->findOrCreateVertex(model, cy, normalKey + (jlong)wrapB, normalB->x, normalB->y, normalB->z, normalB->magnitude, uB, scaleU);
            jint vertIdxC = model->triangleVertexC[origIdx];
            jvm::Ref<VertexNormal> normalC = model->vertexNormals[vertIdxC];
            this->triangleVertexC[n] = this->findOrCreateVertex(model, vertIdxC, normalKey + (jlong)wrapC, normalC->x, normalC->y, normalC->z, normalC->magnitude, scaleW, scaleV);
        } else if (texType == 1) {
            jvm::Ref<TriangleNormal> triNormal = model->triangleNormals[origIdx];
            jlong flatKey = (jlong)((texIdx << 2) + (triNormal->x > 0 ? 1024 : 2048) + ((triNormal->y + 256) << 12) + ((triNormal->z + 256) << 22)) + (((jlong)(vz << 24) + (jlong)(color << 8) + (jlong)alpha) << 32);
            this->triangleVertexA[n] = this->findOrCreateVertex(model, model->triangleVertexA[origIdx], flatKey, triNormal->x, triNormal->y, triNormal->z, 0, uA, vA);
            this->triangleVertexB[n] = this->findOrCreateVertex(model, model->triangleVertexB[origIdx], flatKey + (jlong)wrapB, triNormal->x, triNormal->y, triNormal->z, 0, uB, scaleU);
            this->triangleVertexC[n] = this->findOrCreateVertex(model, model->triangleVertexC[origIdx], flatKey + (jlong)wrapC, triNormal->x, triNormal->y, triNormal->z, 0, scaleW, scaleV);
        }
        if (model->triangleTextures == nullptr) {
            this->triangleTextures[n] = (jshort)-1;
        } else {
            this->triangleTextures[n] = model->triangleTextures[origIdx];
        }
        if (this->triangleBones != nullptr) {
            this->triangleBones[n] = (jbyte)model->triangleBones[origIdx];
        }
        this->triangleColors[n] = model->triangleColors[origIdx];
        if (model->triangleAlpha != nullptr) {
            this->triangleAlpha[n] = model->triangleAlpha[origIdx];
        }
        if (model->triangleSources != nullptr) {
            this->triangleSources[n] = model->triangleSources[origIdx];
        }
    }
    n = 0;
    jshort lastTexture = (jshort)-10000;
    for (color = 0; color < this->triangleCount; color++) {
        tex = this->triangleTextures[color];
        if (tex != lastTexture) {
            n++;
            lastTexture = tex;
        }
    }
    this->textureGroupOffsets = jvm::JArray<jint>(n + 1);
    n = 0;
    lastTexture = (jshort)-10000;
    for (color = 0; color < this->triangleCount; color++) {
        tex = this->triangleTextures[color];
        if (tex != lastTexture) {
            this->textureGroupOffsets[n++] = color;
            lastTexture = tex;
        }
    }
    this->textureGroupOffsets[n] = this->triangleCount;
    GlModel::aLongArray10 = nullptr;
    this->normalX = ArrayUtils::copyOf(this->normalX, this->uniqueVertexCount);
    this->normalY = ArrayUtils::copyOf(this->normalY, this->uniqueVertexCount);
    this->normalZ = ArrayUtils::copyOf(this->normalZ, this->uniqueVertexCount);
    this->normalMagnitude = ArrayUtils::copyOf(this->normalMagnitude, this->uniqueVertexCount);
    this->vertexS = ArrayUtils::copyOf(this->vertexS, this->uniqueVertexCount);
    this->vertexT = ArrayUtils::copyOf(this->vertexT, this->uniqueVertexCount);
}

GlModel::~GlModel() {
}

// client!td.a (FFF)I
jint GlModel::getDominantAxis(jfloat x, jfloat y, jfloat z) {
    jfloat absX = x < 0.0f ? -x : x;
    jfloat absY = y < 0.0f ? -y : y;
    jfloat absZ = z < 0.0f ? -z : z;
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

// client!td.a (IIIIII[FFIF)V
void GlModel::calculateCylindricalUV(jint vx, jint vy, jint vz, jint cx, jint cy, jint cz, jvm::JArray<jfloat> matrix, jfloat scale, jint direction, jfloat speed) {
    jint dx = vx - cx;
    jint dy = vy - cy;
    jint dz = vz - cz;
    jfloat tx = (jfloat)dx * matrix[0] + (jfloat)dy * matrix[1] + (jfloat)dz * matrix[2];
    jfloat ty = (jfloat)dx * matrix[3] + (jfloat)dy * matrix[4] + (jfloat)dz * matrix[5];
    jfloat tz = (jfloat)dx * matrix[6] + (jfloat)dy * matrix[7] + (jfloat)dz * matrix[8];
    jfloat u = (jfloat)std::atan2((jdouble)tx, (jdouble)tz) / 6.2831855f + 0.5f;
    if (scale != 1.0f) {
        u *= scale;
    }
    jfloat v = ty + speed + 0.5f;
    jfloat temp = 0;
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
    GlModel::cylindricalU = u;
    GlModel::cylindricalV = v;
}

// client!td.a (ISIB)I
jint GlModel::packColorToRGBA(jint color, jshort texture, jint lightness, jbyte alpha) {
    jint rgb = Rasteriser::palette[ColorUtils::multiplyLightness2(color, lightness)];
    if (texture != -1) {
        jint brightness = Rasteriser::textureProvider->getTextureBrightness(texture & 0xFFFF);
        jint white = 0;
        jint blended = 0;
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
            jint red = ((rgb >> 16) & 0xFF) * white;
            if (red > 65535) {
                red = 65535;
            }
            blended = ((rgb >> 8) & 0xFF) * white;
            if (blended > 65535) {
                blended = 65535;
            }
            jint blue = (rgb & 0xFF) * white;
            if (blue > 65535) {
                blue = 65535;
            }
            rgb = ((red & 0xFF00) << 8) + (blended & 0xFF00) + (blue >> 8);
        }
    }
    return (rgb << 8) + (255 - (alpha & 0xFF));
}

// client!td.a (IIIIFFF)[F
jvm::JArray<jfloat> GlModel::buildTextureTransformMatrix(jint faceP, jint faceM, jint faceN, jint rotation, jfloat scaleX, jfloat scaleY, jfloat scaleZ) {
    jvm::JArray<jfloat> yawMatrix = jvm::JArray<jfloat>(9);
    jvm::JArray<jfloat> result = jvm::JArray<jfloat>(9);
    jfloat cos = (jfloat)std::cos((jdouble)((jfloat)rotation * 0.024543693f));
    jfloat sin = (jfloat)std::sin((jdouble)((jfloat)rotation * 0.024543693f));
    yawMatrix[0] = cos;
    yawMatrix[1] = 0.0f;
    yawMatrix[2] = sin;
    yawMatrix[3] = 0.0f;
    yawMatrix[4] = 1.0f;
    yawMatrix[5] = 0.0f;
    yawMatrix[6] = -sin;
    yawMatrix[7] = 0.0f;
    yawMatrix[8] = cos;
    jvm::JArray<jfloat> tiltMatrix = jvm::JArray<jfloat>(9);
    jfloat nz = 1.0f;
    jfloat nx = 0.0f;
    jfloat ny = (jfloat)faceM / 32767.0f;
    jfloat sinTilt = -((jfloat)std::sqrt((jdouble)(1.0f - ny * ny)));
    jfloat oneMinusCos = 1.0f - ny;
    jfloat magnitude = (jfloat)std::sqrt((jdouble)(faceP * faceP + faceN * faceN));
    if (magnitude == 0.0f && ny == 0.0f) {
        result = yawMatrix;
    } else {
        if (magnitude != 0.0f) {
            nz = (jfloat)(-faceN) / magnitude;
            nx = (jfloat)faceP / magnitude;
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

// client!td.a (IIIIII[FIF)V
void GlModel::calculateSphericalUV(jint vx, jint vy, jint vz, jint cx, jint cy, jint cz, jvm::JArray<jfloat> matrix, jint direction, jfloat speed) {
    jint dx = vx - cx;
    jint dy = vy - cy;
    jint dz = vz - cz;
    jfloat tx = (jfloat)dx * matrix[0] + (jfloat)dy * matrix[1] + (jfloat)dz * matrix[2];
    jfloat ty = (jfloat)dx * matrix[3] + (jfloat)dy * matrix[4] + (jfloat)dz * matrix[5];
    jfloat tz = (jfloat)dx * matrix[6] + (jfloat)dy * matrix[7] + (jfloat)dz * matrix[8];
    jfloat magnitude = (jfloat)std::sqrt((jdouble)(tx * tx + ty * ty + tz * tz));
    jfloat u = (jfloat)std::atan2((jdouble)tx, (jdouble)tz) / 6.2831855f + 0.5f;
    jfloat v = (jfloat)std::asin((jdouble)(ty / magnitude)) / 3.1415927f + speed + 0.5f;
    jfloat temp = 0;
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
    GlModel::sphericalU = u;
    GlModel::sphericalV = v;
}

// client!td.a (IIIIIII[FIFFF)V
void GlModel::calculatePlanarUV(jint vx, jint vy, jint vz, jint cx, jint cy, jint cz, jint axis, jvm::JArray<jfloat> matrix, jint direction, jfloat speed, jfloat transU, jfloat transV) {
    jint dx = vx - cx;
    jint dy = vy - cy;
    jint dz = vz - cz;
    jfloat tx = (jfloat)dx * matrix[0] + (jfloat)dy * matrix[1] + (jfloat)dz * matrix[2];
    jfloat ty = (jfloat)dx * matrix[3] + (jfloat)dy * matrix[4] + (jfloat)dz * matrix[5];
    jfloat tz = (jfloat)dx * matrix[6] + (jfloat)dy * matrix[7] + (jfloat)dz * matrix[8];
    jfloat u = 0;
    jfloat v = 0;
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
    jfloat temp = 0;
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
    GlModel::planarU = u;
    GlModel::planarV = v;
}

// client!td.v ()V
void GlModel::initCopyTargets() {
    GlModel::entityCopyScratch = jvm::jnew<GlModel>();
    GlModel::entityCopyTarget = jvm::jnew<GlModel>();
    GlModel::animCopyScratch = jvm::jnew<GlModel>();
    GlModel::animCopyTarget = jvm::jnew<GlModel>();
    GlModel::locCopyScratch = jvm::jnew<GlModel>();
    GlModel::locCopyTarget = jvm::jnew<GlModel>();
}

// client!td.a (ZZZ)Lclient!ak;
jvm::Ref<Model> GlModel::copyForAnimation(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals) {
    return this->copyToTarget(shareAlpha, shareColors, shareNormals, GlModel::animCopyTarget, GlModel::animCopyScratch);
}

// client!td.a (IIIIIIIIJILclient!ga;)V
void GlModel::render(jint yaw, jint sinCameraPitch, jint cosCameraPitch, jint sinCameraYaw, jint cosCameraYaw, jint sceneX, jint sceneY, jint sceneZ, jlong key, jint plane, jvm::Ref<ParticleSystem> particleSystem) {
    RT4_NOT_PORTED("GlModel.render(int, int, int, int, int, int, int, int, long, int, ParticleSystem)");
    /* Java:
    {
        if (this.uniqueVertexCount == 0) {
            return;
        }
        if (!this.bounds.valid) {
            this.calculateBounds();
        }
        short cylinderRadius = this.bounds.cylinderRadius;
        short minY = this.bounds.minY;
        short maxY = this.bounds.maxY;
        int rotatedZ = sceneZ * cosCameraYaw - sceneX * sinCameraYaw >> 16;
        int projectedDepth = sceneY * sinCameraPitch + rotatedZ * cosCameraPitch >> 16;
        int nearClip = projectedDepth + (cylinderRadius * cosCameraPitch + maxY * sinCameraPitch >> 16);
        if (nearClip <= 50) {
            return;
        }
        int farClip = projectedDepth + (-cylinderRadius * cosCameraPitch + minY * sinCameraPitch >> 16);
        if (farClip >= GlobalConfig.VIEW_DISTANCE) {
            return;
        }
        int projectedX = sceneZ * sinCameraYaw + sceneX * cosCameraYaw >> 16;
        int rightEdge = projectedX + cylinderRadius << 9;
        if (rightEdge / nearClip <= Rasteriser.screenLowerX) {
            return;
        }
        int leftEdge = projectedX - cylinderRadius << 9;
        if (leftEdge / nearClip >= Rasteriser.screenUpperX) {
            return;
        }
        int projectedY = sceneY * cosCameraPitch - rotatedZ * sinCameraPitch >> 16;
        int topEdge = projectedY + (cylinderRadius * sinCameraPitch + maxY * cosCameraPitch >> 16) << 9;
        if (topEdge / nearClip <= Rasteriser.screenLowerY) {
            return;
        }
        int bottomEdge = projectedY + (-cylinderRadius * sinCameraPitch + minY * cosCameraPitch >> 16) << 9;
        if (bottomEdge / nearClip >= Rasteriser.screenUpperY) {
            return;
        }
        int sinYaw = 0;
        int cosYaw = 0;
        if (yaw != 0) {
            sinYaw = MathUtils.sin[yaw];
            cosYaw = MathUtils.cos[yaw];
        }
        boolean roofVisibilityLocPick = API.IsRoofVisibilityLocPickable(key);
        boolean miniMenuPick = key > 0L;
        if ((miniMenuPick || roofVisibilityLocPick) && RawModel.allowInput && farClip > 0) {
            int minScreenX;
            int maxScreenX;
            if (projectedX > 0) {
                minScreenX = leftEdge / nearClip;
                maxScreenX = rightEdge / farClip;
            } else {
                minScreenX = leftEdge / farClip;
                maxScreenX = rightEdge / nearClip;
            }
            int minScreenY;
            int maxScreenY;
            if (projectedY > 0) {
                minScreenY = bottomEdge / nearClip;
                maxScreenY = topEdge / farClip;
            } else {
                minScreenY = bottomEdge / farClip;
                maxScreenY = topEdge / nearClip;
            }
            if (pickScreenX >= minScreenX && pickScreenX <= maxScreenX && RawModel.pickScreenY >= minScreenY && RawModel.pickScreenY <= maxScreenY) {
                minScreenX = 999999;
                maxScreenX = -999999;
                minScreenY = 999999;
                maxScreenY = -999999;
                short boundsMinX = this.bounds.minX;
                short boundsMaxX = this.bounds.maxX;
                short boundsMinZ = this.bounds.minZ;
                short boundsMaxZ = this.bounds.maxZ;
                int[] cornersX = new int[]{boundsMinX, boundsMaxX, boundsMinX, boundsMaxX, boundsMinX, boundsMaxX, boundsMinX, boundsMaxX};
                int[] cornersZ = new int[]{boundsMinZ, boundsMinZ, boundsMaxZ, boundsMaxZ, boundsMinZ, boundsMinZ, boundsMaxZ, boundsMaxZ};
                int[] cornersY = new int[]{minY, minY, minY, minY, maxY, maxY, maxY, maxY};
                int ci;
                int cx;
                int cy;
                int cz;
                int temp;
                int screenX;
                int screenY;
                for (ci = 0; ci < 8; ci++) {
                    cx = cornersX[ci];
                    cy = cornersY[ci];
                    cz = cornersZ[ci];
                    if (yaw != 0) {
                        temp = cz * sinYaw + cx * cosYaw >> 16;
                        cz = cz * cosYaw - cx * sinYaw >> 16;
                        cx = temp;
                    }
                    cx += sceneX;
                    cy += sceneY;
                    cz += sceneZ;
                    temp = cz * sinCameraYaw + cx * cosCameraYaw >> 16;
                    cz = cz * cosCameraYaw - cx * sinCameraYaw >> 16;
                    cx = temp;
                    temp = cy * cosCameraPitch - cz * sinCameraPitch >> 16;
                    cz = cy * sinCameraPitch + cz * cosCameraPitch >> 16;
                    if (cz > 0) {
                        screenX = (cx << 9) / cz;
                        screenY = (temp << 9) / cz;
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
                if (pickScreenX >= minScreenX && pickScreenX <= maxScreenX && RawModel.pickScreenY >= minScreenY && RawModel.pickScreenY <= maxScreenY) {
                    if (this.pickable) {
                        if (miniMenuPick) {
                            Model.pickResults[MiniMenu.pickResultCount++] = key;
                        }
                        if (roofVisibilityLocPick) {
                            API.ReportRoofVisibilityLoc(key, plane);
                        }
                    } else {
                        if (this.vertexX == null || this.vertexY == null || this.vertexZ == null || this.vertexOffsets == null || this.vertexLookup == null || this.triangleVertexA == null || this.triangleVertexB == null || this.triangleVertexC == null) {
                            if (roofVisibilityLocPick) {
                                API.ReportRoofVisibilityLoc(key, plane);
                            }
                        } else {
                            if (pickVertexScreenX.length < this.uniqueVertexCount) {
                                pickVertexScreenX = new int[this.uniqueVertexCount];
                                pickVertexScreenY = new int[this.uniqueVertexCount];
                            }
                            ci = 0;
                            processRoofCheck:
                            while (true) {
                                if (ci >= this.vertexCount) {
                                    ci = 0;
                                    while (true) {
                                        if (ci >= this.triangleCount) {
                                            break processRoofCheck;
                                        }
                                        short triA = this.triangleVertexA[ci];
                                        short triB = this.triangleVertexB[ci];
                                        short triC = this.triangleVertexC[ci];
                                        if (this.pointWithinTriangle(pickScreenX, RawModel.pickScreenY, pickVertexScreenY[triA], pickVertexScreenY[triB], pickVertexScreenY[triC], pickVertexScreenX[triA], pickVertexScreenX[triB], pickVertexScreenX[triC])) {
                                            if (miniMenuPick) {
                                                Model.pickResults[MiniMenu.pickResultCount++] = key;
                                            }
                                            if (roofVisibilityLocPick) {
                                                API.ReportRoofVisibilityLoc(key, plane);
                                            }
                                            break processRoofCheck;
                                        }
                                        ci++;
                                    }
                                }
                                cx = this.vertexX[ci];
                                cy = this.vertexY[ci];
                                cz = this.vertexZ[ci];
                                if (yaw != 0) {
                                    temp = cz * sinYaw + cx * cosYaw >> 16;
                                    cz = cz * cosYaw - cx * sinYaw >> 16;
                                    cx = temp;
                                }
                                cx += sceneX;
                                cy += sceneY;
                                cz += sceneZ;
                                temp = cz * sinCameraYaw + cx * cosCameraYaw >> 16;
                                cz = cz * cosCameraYaw - cx * sinCameraYaw >> 16;
                                cx = temp;
                                temp = cy * cosCameraPitch - cz * sinCameraPitch >> 16;
                                cz = cy * sinCameraPitch + cz * cosCameraPitch >> 16;
                                if (cz < 50) {
                                    break;
                                }
                                screenX = (cx << 9) / cz;
                                screenY = (temp << 9) / cz;
                                int offsetStart = this.vertexOffsets[ci];
                                int offsetEnd = this.vertexOffsets[ci + 1];
                                for (int oi = offsetStart; oi < offsetEnd; oi++) {
                                    int uniqueIdx = this.vertexLookup[oi] - 1;
                                    if (uniqueIdx == -1) {
                                        break;
                                    }
                                    pickVertexScreenX[uniqueIdx] = screenX;
                                    pickVertexScreenY[uniqueIdx] = screenY;
                                }
                                ci++;
                            }
                        }
                    }
                }
            }
        }
        GL2 gl = GlRenderer.gl;
        gl.glPushMatrix();
        gl.glTranslatef((float) sceneX, (float) sceneY, (float) sceneZ);
        gl.glRotatef((float) yaw * 0.17578125F, 0.0F, 1.0F, 0.0F);
        this.ensureBuffersAndDraw();
        gl.glRotatef((float) -yaw * 0.17578125F, 0.0F, 1.0F, 0.0F);
        gl.glTranslatef((float) -sceneX, (float) -sceneY, (float) -sceneZ);
        gl.glPopMatrix();
    }
    */
}

// client!td.m ()V
void GlModel::rotateClockwiseAll() {
    if (this->normalX == nullptr) {
        this->rotateClockwise();
        return;
    }
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        jint temp = this->vertexZ[i];
        this->vertexZ[i] = this->vertexX[i];
        this->vertexX[i] = -temp;
    }
    for (i = 0; i < this->uniqueVertexCount; i++) {
        jshort tempN = this->normalZ[i];
        this->normalZ[i] = this->normalX[i];
        this->normalX[i] = (jshort)(-tempN);
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
    if (this->normalsBuffer != nullptr) {
        this->normalsBuffer->valid = false;
    }
}

// client!td.n ()I
jint GlModel::getAmbientIntensity() {
    return (jint)this->ambient;
}

// client!td.c (I)V
void GlModel::rotateZ(jint angle) {
    jint sinAngle = MathUtils::sin[angle];
    jint cosAngle = MathUtils::cos[angle];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint newX = (this->vertexY[i] * sinAngle + this->vertexX[i] * cosAngle) >> 16;
        this->vertexY[i] = (this->vertexY[i] * cosAngle - this->vertexX[i] * sinAngle) >> 16;
        this->vertexX[i] = newX;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.g ()I
jint GlModel::getMaxX() {
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    return (jint)this->bounds->maxX;
}

// client!td.c ()I
jint GlModel::getMaxZ() {
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    return (jint)this->bounds->maxZ;
}

// client!td.a ()Z
jboolean GlModel::canMerge() {
    return this->mergeable && this->vertexX != nullptr && this->normalX != nullptr;
}

// client!td.k ()I
jint GlModel::getMinZ() {
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    return (jint)this->bounds->minZ;
}

// client!td.c (III)V
void GlModel::translate(jint dx, jint dy, jint dz) {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] += dx;
        this->vertexY[i] += dy;
        this->vertexZ[i] += dz;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.b (ZZZ)Lclient!ak;
jvm::Ref<Model> GlModel::copyForLoc(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals) {
    return this->copyToTarget(shareAlpha, shareColors, shareNormals, GlModel::locCopyTarget, GlModel::locCopyScratch);
}

// client!td.a (Lclient!th;IIIZ)V
void GlModel::mergeNormals(jvm::Ref<Entity> other, jint offsetX, jint offsetY, jint offsetZ, jboolean recolor) {
    jvm::Ref<GlModel> otherModel = jvm::jcast<GlModel>(other);
    if ((this->triangleCount == 0) || (otherModel->triangleCount == 0)) {
        return;
    }
    jint otherVertexCount = otherModel->vertexCount;
    jvm::JArray<jint> otherVertexX = otherModel->vertexX;
    jvm::JArray<jint> otherVertexY = otherModel->vertexY;
    jvm::JArray<jint> otherVertexZ = otherModel->vertexZ;
    jvm::JArray<jshort> otherNormalX = otherModel->normalX;
    jvm::JArray<jshort> otherNormalY = otherModel->normalY;
    jvm::JArray<jshort> otherNormalZ = otherModel->normalZ;
    jvm::JArray<jshort> otherNormalMag = otherModel->normalMagnitude;
    jvm::JArray<jshort> recolorSrc;
    jvm::JArray<jshort> recolorDst;
    jvm::JArray<jshort> retextureSrc;
    jvm::JArray<jshort> retextureDst;
    if (this->recoloring == nullptr) {
        recolorSrc = nullptr;
        recolorDst = nullptr;
        retextureSrc = nullptr;
        retextureDst = nullptr;
    } else {
        recolorSrc = this->recoloring->recolorSrc;
        recolorDst = this->recoloring->recolorDst;
        retextureSrc = this->recoloring->retextureSrc;
        retextureDst = this->recoloring->retextureDst;
    }
    jvm::JArray<jshort> otherRecolorSrc;
    jvm::JArray<jshort> otherRecolorDst;
    jvm::JArray<jshort> otherRetextureSrc;
    jvm::JArray<jshort> otherRetextureDst;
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
    jvm::JArray<jint> otherOffsets = otherModel->vertexOffsets;
    jvm::JArray<jshort> otherLookup = otherModel->vertexLookup;
    if (!otherModel->bounds->valid) {
        otherModel->calculateBounds();
    }
    jshort otherMinY = otherModel->bounds->minY;
    jshort otherMaxY = otherModel->bounds->maxY;
    jshort otherMinX = otherModel->bounds->minX;
    jshort otherMaxX = otherModel->bounds->maxX;
    jshort otherMinZ = otherModel->bounds->minZ;
    jshort otherMaxZ = otherModel->bounds->maxZ;
    for (jint i = 0; i < this->vertexCount; i++) {
        jint dy = this->vertexY[i] - offsetY;
        if (dy >= otherMinY && dy <= otherMaxY) {
            jint dx = this->vertexX[i] - offsetX;
            if (dx >= otherMinX && dx <= otherMaxX) {
                jint dz = this->vertexZ[i] - offsetZ;
                if (dz >= otherMinZ && dz <= otherMaxZ) {
                    jint thisUniqueIdx = -1;
                    jint startOff = this->vertexOffsets[i];
                    jint endOff = this->vertexOffsets[i + 1];
                    jint j = 0;
                    for (j = startOff; j < endOff; j++) {
                        thisUniqueIdx = this->vertexLookup[j] - 1;
                        if ((thisUniqueIdx == -1) || (this->normalMagnitude[thisUniqueIdx] != 0)) {
                            break;
                        }
                    }
                    if (thisUniqueIdx != -1) {
                        for (j = 0; j < otherVertexCount; j++) {
                            if (dx == otherVertexX[j] && dz == otherVertexZ[j] && dy == otherVertexY[j]) {
                                jint otherUniqueIdx = -1;
                                startOff = otherOffsets[j];
                                endOff = otherOffsets[j + 1];
                                for (jint k = startOff; k < endOff; k++) {
                                    otherUniqueIdx = otherLookup[k] - 1;
                                    if ((otherUniqueIdx == -1) || (otherNormalMag[otherUniqueIdx] != 0)) {
                                        break;
                                    }
                                }
                                if (otherUniqueIdx != -1) {
                                    if (recolorSrc == nullptr) {
                                        this->recoloring = jvm::jnew<GlModelRecoloring>();
                                        recolorSrc = this->recoloring->recolorSrc = ArrayUtils::copyOfNullable(this->normalX);
                                        recolorDst = this->recoloring->recolorDst = ArrayUtils::copyOfNullable(this->normalY);
                                        retextureSrc = this->recoloring->retextureSrc = ArrayUtils::copyOfNullable(this->normalZ);
                                        retextureDst = this->recoloring->retextureDst = ArrayUtils::copyOfNullable(this->normalMagnitude);
                                    }
                                    if (otherRecolorSrc == nullptr) {
                                        jvm::Ref<GlModelRecoloring> otherRecoloring = otherModel->recoloring = jvm::jnew<GlModelRecoloring>();
                                        otherRecolorSrc = otherRecoloring->recolorSrc = ArrayUtils::copyOfNullable(otherNormalX);
                                        otherRecolorDst = otherRecoloring->recolorDst = ArrayUtils::copyOfNullable(otherNormalY);
                                        otherRetextureSrc = otherRecoloring->retextureSrc = ArrayUtils::copyOfNullable(otherNormalZ);
                                        otherRetextureDst = otherRecoloring->retextureDst = ArrayUtils::copyOfNullable(otherNormalMag);
                                    }
                                    jshort nx = this->normalX[thisUniqueIdx];
                                    jshort ny = this->normalY[thisUniqueIdx];
                                    jshort nz = this->normalZ[thisUniqueIdx];
                                    jshort nm = this->normalMagnitude[thisUniqueIdx];
                                    startOff = otherOffsets[j];
                                    endOff = otherOffsets[j + 1];
                                    jint ri = 0;
                                    jint uniqueIdx = 0;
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
                                    startOff = this->vertexOffsets[i];
                                    endOff = this->vertexOffsets[i + 1];
                                    for (ri = startOff; ri < endOff; ri++) {
                                        uniqueIdx = this->vertexLookup[ri] - 1;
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

// client!td.a (IIIIIIIJ)V
void GlModel::setCamera(jint yaw, jint roll, jint pitch, jint offsetX, jint offsetY, jint offsetZ, jlong key) {
    RT4_NOT_PORTED("GlModel.setCamera(int, int, int, int, int, int, long)");
    /* Java:
    {
        if (this.uniqueVertexCount == 0) {
            return;
        }
        GL2 gl = GlRenderer.gl;
        gl.glPushMatrix();
        if (pitch != 0) {
            gl.glRotatef((float) pitch * 0.17578125F, 1.0F, 0.0F, 0.0F);
        }
        gl.glTranslatef((float) offsetX, (float) offsetY, (float) offsetZ);
        if (yaw != 0) {
            gl.glRotatef((float) yaw * 0.17578125F, 0.0F, 1.0F, 0.0F);
        }
        if (roll != 0) {
            gl.glRotatef((float) -roll * 0.17578125F, 0.0F, 0.0F, 1.0F);
        }
        this.ensureBuffersAndDraw();
        gl.glPopMatrix();
    }
    */
}

// client!td.a (Lclient!gb;IJIIIIFF)S
jshort GlModel::findOrCreateVertex(jvm::Ref<RawModel> model, jint vertexIndex, jlong key, jint normalX, jint normalY, jint normalZ, jint normalMagnitude, jfloat u, jfloat v) {
    jint startOffset = this->vertexOffsets[vertexIndex];
    jint endOffset = this->vertexOffsets[vertexIndex + 1];
    jint insertIdx = 0;
    for (jint i = startOffset; i < endOffset; i++) {
        jshort existing = this->vertexLookup[i];
        if (existing == 0) {
            insertIdx = i;
            break;
        }
        if (GlModel::aLongArray10[i] == key) {
            return (jshort)(existing - 1);
        }
    }
    this->vertexLookup[insertIdx] = (jshort)(this->uniqueVertexCount + 1);
    GlModel::aLongArray10[insertIdx] = key;
    this->normalX[this->uniqueVertexCount] = (jshort)normalX;
    this->normalY[this->uniqueVertexCount] = (jshort)normalY;
    this->normalZ[this->uniqueVertexCount] = (jshort)normalZ;
    this->normalMagnitude[this->uniqueVertexCount] = (jshort)normalMagnitude;
    this->vertexS[this->uniqueVertexCount] = u;
    this->vertexT[this->uniqueVertexCount] = v;
    return (jshort)(this->uniqueVertexCount++);
}

// client!td.b (I)V
void GlModel::rotateY(jint angle) {
    jint sinAngle = MathUtils::sin[angle];
    jint cosAngle = MathUtils::cos[angle];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint newX = (this->vertexZ[i] * sinAngle + this->vertexX[i] * cosAngle) >> 16;
        this->vertexZ[i] = (this->vertexZ[i] * cosAngle - this->vertexX[i] * sinAngle) >> 16;
        this->vertexX[i] = newX;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.a (I[IIIIZI[I)V
void GlModel::transformMaskedBone(jint transformType, jvm::JArray<jint> labels, jint transformX, jint transformY, jint transformZ, jboolean delayed, jint mask, jvm::JArray<jint> matrix) {
    jint labelCount = labels.length();
    jint count = 0;
    jint i = 0;
    jint j = 0;
    jint vertIdx = 0;
    jint rz = 0;
    if (transformType == 0) {
        transformX <<= 4;
        transformY <<= 4;
        transformZ <<= 4;
        count = 0;
        GlModel::originX = 0;
        GlModel::originY = 0;
        GlModel::originZ = 0;
        for (i = 0; i < labelCount; i++) {
            rz = labels[i];
            if (rz < this->boneVertices.length()) {
                jvm::JArray<jint> boneVerts = this->boneVertices[rz];
                for (j = 0; j < boneVerts.length(); j++) {
                    vertIdx = boneVerts[j];
                    if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vertIdx]) != 0)) {
                        GlModel::originX += this->vertexX[vertIdx];
                        GlModel::originY += this->vertexY[vertIdx];
                        GlModel::originZ += this->vertexZ[vertIdx];
                        count++;
                    }
                }
            }
        }
        if (count > 0) {
            GlModel::originX = jvm::idiv(GlModel::originX, count) + transformX;
            GlModel::originY = jvm::idiv(GlModel::originY, count) + transformY;
            GlModel::originZ = jvm::idiv(GlModel::originZ, count) + transformZ;
            GlModel::originValid = true;
        } else {
            GlModel::originX = transformX;
            GlModel::originY = transformY;
            GlModel::originZ = transformZ;
        }
        return;
    }
    jvm::JArray<jint> verts;
    jint k = 0;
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
                    if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[j]) != 0)) {
                        this->vertexX[j] += transformX;
                        this->vertexY[j] += transformY;
                        this->vertexZ[j] += transformZ;
                    }
                }
            }
        }
        return;
    }
    jint rx = 0;
    jint ry = 0;
    jint rResult = 0;
    jint sinAngle = 0;
    jint cosAngle = 0;
    jint rotTemp = 0;
    jint sinZ = 0;
    jint cosTimeSinZ = 0;
    jint sinTimesZ = 0;
    jint relY = 0;
    jint relZ = 0;
    jint pivotX = 0;
    jint pivotZ = 0;
    jint mi = 0;
    jint mj = 0;
    jint sum = 0;
    jvm::JArray<jint> finalMatrix;
    jint fi = 0;
    jint fj = 0;
    jint fk = 0;
    jint li = 0;
    jint boneId = 0;
    if (transformType == 2) {
        if (matrix == nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneVertices.length()) {
                    verts = this->boneVertices[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[j]) != 0)) {
                            this->vertexX[j] -= GlModel::originX;
                            this->vertexY[j] -= GlModel::originY;
                            this->vertexZ[j] -= GlModel::originZ;
                            if (transformZ != 0) {
                                vertIdx = MathUtils::sin[transformZ];
                                rx = MathUtils::cos[transformZ];
                                ry = (this->vertexY[j] * vertIdx + this->vertexX[j] * rx + 32767) >> 16;
                                this->vertexY[j] = (this->vertexY[j] * rx + 32767 - this->vertexX[j] * vertIdx) >> 16;
                                this->vertexX[j] = ry;
                            }
                            if (transformX != 0) {
                                vertIdx = MathUtils::sin[transformX];
                                rx = MathUtils::cos[transformX];
                                ry = (this->vertexY[j] * rx + 32767 - this->vertexZ[j] * vertIdx) >> 16;
                                this->vertexZ[j] = (this->vertexY[j] * vertIdx + this->vertexZ[j] * rx + 32767) >> 16;
                                this->vertexY[j] = ry;
                            }
                            if (transformY != 0) {
                                vertIdx = MathUtils::sin[transformY];
                                rx = MathUtils::cos[transformY];
                                ry = (this->vertexZ[j] * vertIdx + this->vertexX[j] * rx + 32767) >> 16;
                                this->vertexZ[j] = (this->vertexZ[j] * rx + 32767 - this->vertexX[j] * vertIdx) >> 16;
                                this->vertexX[j] = ry;
                            }
                            this->vertexX[j] += GlModel::originX;
                            this->vertexY[j] += GlModel::originY;
                            this->vertexZ[j] += GlModel::originZ;
                        }
                    }
                }
            }
            if (delayed && this->normalX != nullptr) {
                for (count = 0; count < labelCount; count++) {
                    i = labels[count];
                    if (i < this->boneVertices.length()) {
                        verts = this->boneVertices[i];
                        for (k = 0; k < verts.length(); k++) {
                            j = verts[k];
                            if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[j]) != 0)) {
                                vertIdx = this->vertexOffsets[j];
                                rx = this->vertexOffsets[j + 1];
                                for (ry = vertIdx; ry < rx; ry++) {
                                    rResult = this->vertexLookup[ry] - 1;
                                    if (rResult == -1) {
                                        break;
                                    }
                                    if (transformZ != 0) {
                                        sinAngle = MathUtils::sin[transformZ];
                                        cosAngle = MathUtils::cos[transformZ];
                                        rotTemp = (this->normalY[rResult] * sinAngle + this->normalX[rResult] * cosAngle + 32767) >> 16;
                                        this->normalY[rResult] = (jshort)((this->normalY[rResult] * cosAngle + 32767 - this->normalX[rResult] * sinAngle) >> 16);
                                        this->normalX[rResult] = (jshort)rotTemp;
                                    }
                                    if (transformX != 0) {
                                        sinAngle = MathUtils::sin[transformX];
                                        cosAngle = MathUtils::cos[transformX];
                                        rotTemp = (this->normalY[rResult] * cosAngle + 32767 - this->normalZ[rResult] * sinAngle) >> 16;
                                        this->normalZ[rResult] = (jshort)((this->normalY[rResult] * sinAngle + this->normalZ[rResult] * cosAngle + 32767) >> 16);
                                        this->normalY[rResult] = (jshort)rotTemp;
                                    }
                                    if (transformY != 0) {
                                        sinAngle = MathUtils::sin[transformY];
                                        cosAngle = MathUtils::cos[transformY];
                                        rotTemp = (this->normalZ[rResult] * sinAngle + this->normalX[rResult] * cosAngle + 32767) >> 16;
                                        this->normalZ[rResult] = (jshort)((this->normalZ[rResult] * cosAngle + 32767 - this->normalX[rResult] * sinAngle) >> 16);
                                        this->normalX[rResult] = (jshort)rotTemp;
                                    }
                                }
                            }
                        }
                    }
                }
                if (this->normalsBuffer != nullptr) {
                    this->normalsBuffer->valid = false;
                }
            }
        } else {
            count = matrix[9] << 4;
            i = matrix[10] << 4;
            rz = matrix[11] << 4;
            k = matrix[12] << 4;
            j = matrix[13] << 4;
            vertIdx = matrix[14] << 4;
            if (GlModel::originValid) {
                rx = (matrix[0] * GlModel::originX + matrix[3] * GlModel::originY + matrix[6] * GlModel::originZ + 16384) >> 15;
                ry = (matrix[1] * GlModel::originX + matrix[4] * GlModel::originY + matrix[7] * GlModel::originZ + 16384) >> 15;
                rResult = (matrix[2] * GlModel::originX + matrix[5] * GlModel::originY + matrix[8] * GlModel::originZ + 16384) >> 15;
                rx += k;
                ry += j;
                rResult += vertIdx;
                GlModel::originX = rx;
                GlModel::originY = ry;
                GlModel::originZ = rResult;
                GlModel::originValid = false;
            }
            jvm::JArray<jint> rotMatrix = jvm::JArray<jint>(9);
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
            jint relX = (rotMatrix[0] * -GlModel::originX + rotMatrix[1] * -GlModel::originY + rotMatrix[2] * -GlModel::originZ + 16384) >> 15;
            relY = (rotMatrix[3] * -GlModel::originX + rotMatrix[4] * -GlModel::originY + rotMatrix[5] * -GlModel::originZ + 16384) >> 15;
            relZ = (rotMatrix[6] * -GlModel::originX + rotMatrix[7] * -GlModel::originY + rotMatrix[8] * -GlModel::originZ + 16384) >> 15;
            pivotX = relX + GlModel::originX;
            jint pivotY = relY + GlModel::originY;
            pivotZ = relZ + GlModel::originZ;
            jvm::JArray<jint> composedMatrix = jvm::JArray<jint>(9);
            for (mi = 0; mi < 3; mi++) {
                for (mj = 0; mj < 3; mj++) {
                    sum = 0;
                    for (jint mk = 0; mk < 3; mk++) {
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
            finalMatrix = jvm::JArray<jint>(9);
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
                    jvm::JArray<jint> boneVertices = this->boneVertices[boneId];
                    for (jint bi = 0; bi < boneVertices.length(); bi++) {
                        jint vi = boneVertices[bi];
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vi]) != 0)) {
                            jint newX = (finalMatrix[0] * this->vertexX[vi] + finalMatrix[1] * this->vertexY[vi] + finalMatrix[2] * this->vertexZ[vi] + 16384) >> 15;
                            jint newY = (finalMatrix[3] * this->vertexX[vi] + finalMatrix[4] * this->vertexY[vi] + finalMatrix[5] * this->vertexZ[vi] + 16384) >> 15;
                            jint newZ = (finalMatrix[6] * this->vertexX[vi] + finalMatrix[7] * this->vertexY[vi] + finalMatrix[8] * this->vertexZ[vi] + 16384) >> 15;
                            jint finalX = newX + fi;
                            jint finalY = newY + fj;
                            jint finalZ = newZ + fk;
                            this->vertexX[vi] = finalX;
                            this->vertexY[vi] = finalY;
                            this->vertexZ[vi] = finalZ;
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
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[j]) != 0)) {
                            this->vertexX[j] -= GlModel::originX;
                            this->vertexY[j] -= GlModel::originY;
                            this->vertexZ[j] -= GlModel::originZ;
                            this->vertexX[j] = (this->vertexX[j] * transformX) >> 7;
                            this->vertexY[j] = (this->vertexY[j] * transformY) >> 7;
                            this->vertexZ[j] = (this->vertexZ[j] * transformZ) >> 7;
                            this->vertexX[j] += GlModel::originX;
                            this->vertexY[j] += GlModel::originY;
                            this->vertexZ[j] += GlModel::originZ;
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
            if (GlModel::originValid) {
                rx = (matrix[0] * GlModel::originX + matrix[3] * GlModel::originY + matrix[6] * GlModel::originZ + 16384) >> 15;
                ry = (matrix[1] * GlModel::originX + matrix[4] * GlModel::originY + matrix[7] * GlModel::originZ + 16384) >> 15;
                rResult = (matrix[2] * GlModel::originX + matrix[5] * GlModel::originY + matrix[8] * GlModel::originZ + 16384) >> 15;
                rx += k;
                ry += j;
                rResult += vertIdx;
                GlModel::originX = rx;
                GlModel::originY = ry;
                GlModel::originZ = rResult;
                GlModel::originValid = false;
            }
            rx = (transformX << 15) >> 7;
            ry = (transformY << 15) >> 7;
            rResult = (transformZ << 15) >> 7;
            sinAngle = (rx * -GlModel::originX + 16384) >> 15;
            cosAngle = (ry * -GlModel::originY + 16384) >> 15;
            rotTemp = (rResult * -GlModel::originZ + 16384) >> 15;
            sinZ = sinAngle + GlModel::originX;
            cosTimeSinZ = cosAngle + GlModel::originY;
            sinTimesZ = rotTemp + GlModel::originZ;
            jvm::JArray<jint> scaleMatrix = jvm::JArray<jint>{(rx * matrix[0] + 16384) >> 15, (rx * matrix[3] + 16384) >> 15, (rx * matrix[6] + 16384) >> 15, (ry * matrix[1] + 16384) >> 15, (ry * matrix[4] + 16384) >> 15, (ry * matrix[7] + 16384) >> 15, (rResult * matrix[2] + 16384) >> 15, (rResult * matrix[5] + 16384) >> 15, (rResult * matrix[8] + 16384) >> 15};
            relY = (rx * k + 16384) >> 15;
            relZ = (ry * j + 16384) >> 15;
            pivotX = (rResult * vertIdx + 16384) >> 15;
            jint scalePivotX = relY + sinZ;
            jint scalePivotY = relZ + cosTimeSinZ;
            jint scalePivotZ = pivotX + sinTimesZ;
            jvm::JArray<jint> scaleComposed = jvm::JArray<jint>(9);
            jint si = 0;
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
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[fj]) != 0)) {
                            fk = (scaleComposed[0] * this->vertexX[fj] + scaleComposed[1] * this->vertexY[fj] + scaleComposed[2] * this->vertexZ[fj] + 16384) >> 15;
                            li = (scaleComposed[3] * this->vertexX[fj] + scaleComposed[4] * this->vertexY[fj] + scaleComposed[5] * this->vertexZ[fj] + 16384) >> 15;
                            boneId = (scaleComposed[6] * this->vertexX[fj] + scaleComposed[7] * this->vertexY[fj] + scaleComposed[8] * this->vertexZ[fj] + 16384) >> 15;
                            jint resultX = fk + pivotZ;
                            jint resultY = li + si;
                            jint resultZ = boneId + mi;
                            this->vertexX[fj] = resultX;
                            this->vertexY[fj] = resultY;
                            this->vertexZ[fj] = resultZ;
                        }
                    }
                }
            }
        }
    } else if (transformType == 5) {
        if (this->boneTriangles != nullptr && this->triangleAlpha != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneTriangles.length()) {
                    verts = this->boneTriangles[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        if ((this->triangleSources == nullptr) || ((mask & this->triangleSources[j]) != 0)) {
                            vertIdx = (this->triangleAlpha[j] & 0xFF) + transformX * 8;
                            if (vertIdx < 0) {
                                vertIdx = 0;
                            } else if (vertIdx > 255) {
                                vertIdx = 255;
                            }
                            this->triangleAlpha[j] = (jbyte)vertIdx;
                        }
                    }
                    if (verts.length() > 0) {
                        this->colorBuffer->valid = false;
                    }
                }
            }
        }
    } else if (transformType == 7 && this->boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneTriangles.length()) {
                verts = this->boneTriangles[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    if ((this->triangleSources == nullptr) || ((mask & this->triangleSources[j]) != 0)) {
                        vertIdx = this->triangleColors[j] & 0xFFFF;
                        rx = (vertIdx >> 10) & 0x3F;
                        ry = (vertIdx >> 7) & 0x7;
                        rResult = vertIdx & 0x7F;
                        jint newHue = (rx + transformX) & 0x3F;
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
                        this->triangleColors[j] = (jshort)((newHue << 10) | (ry << 7) | rResult);
                    }
                }
                if (verts.length() > 0) {
                    this->colorBuffer->valid = false;
                }
            }
        }
    }
}

// client!td.b ()I
jint GlModel::getMinY() {
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    return (jint)this->bounds->minY;
}

// client!td.o ()V
void GlModel::createBones() {
    jvm::JArray<jint> counts;
    jint maxBone = 0;
    jint count = 0;
    jint i = 0;
    jint boneId = 0;
    if (this->vertexBones != nullptr) {
        counts = jvm::JArray<jint>(256);
        maxBone = 0;
        for (i = 0; i < this->vertexCount; i++) {
            boneId = this->vertexBones[i] & 0xFF;
            count = counts[boneId]++;
            if (boneId > maxBone) {
                maxBone = boneId;
            }
        }
        this->boneVertices = jvm::JArray<jvm::JArray<jint> >(maxBone + 1);
        for (i = 0; i <= maxBone; i++) {
            this->boneVertices[i] = jvm::JArray<jint>(counts[i]);
            counts[i] = 0;
        }
        i = 0;
        while (i < this->vertexCount) {
            boneId = this->vertexBones[i] & 0xFF;
            [&]() -> jint { jvm::JArray<jint> seq1 = this->boneVertices[boneId]; jint seq2 = counts[boneId]++; return seq1[seq2] = i++; }();
        }
        this->vertexBones = nullptr;
    }
    if (this->triangleBones == nullptr) {
        return;
    }
    counts = jvm::JArray<jint>(256);
    maxBone = 0;
    for (i = 0; i < this->triangleCount; i++) {
        boneId = this->triangleBones[i] & 0xFF;
        count = counts[boneId]++;
        if (boneId > maxBone) {
            maxBone = boneId;
        }
    }
    this->boneTriangles = jvm::JArray<jvm::JArray<jint> >(maxBone + 1);
    for (i = 0; i <= maxBone; i++) {
        this->boneTriangles[i] = jvm::JArray<jint>(counts[i]);
        counts[i] = 0;
    }
    i = 0;
    while (i < this->triangleCount) {
        boneId = this->triangleBones[i] & 0xFF;
        [&]() -> jint { jvm::JArray<jint> seq3 = this->boneTriangles[boneId]; jint seq4 = counts[boneId]++; return seq3[seq4] = i++; }();
    }
    this->triangleBones = nullptr;
}

// client!td.e (I)V
void GlModel::setDiffuseIntensity(jint value) {
    this->contrast = (jshort)value;
    if (this->normalsBuffer != nullptr) {
        this->normalsBuffer->valid = false;
    }
}

// client!td.p ()V
void GlModel::rotate180All() {
    if (this->normalX == nullptr) {
        this->rotate180();
        return;
    }
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] = -this->vertexX[i];
        this->vertexZ[i] = -this->vertexZ[i];
    }
    for (i = 0; i < this->uniqueVertexCount; i++) {
        this->normalX[i] = (jshort)(-this->normalX[i]);
        this->normalZ[i] = (jshort)(-this->normalZ[i]);
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
    if (this->normalsBuffer != nullptr) {
        this->normalsBuffer->valid = false;
    }
}

// client!td.b (III)V
void GlModel::resize(jint scaleX, jint scaleY, jint scaleZ) {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] = (this->vertexX[i] * scaleX) >> 7;
        this->vertexY[i] = (this->vertexY[i] * scaleY) >> 7;
        this->vertexZ[i] = (this->vertexZ[i] * scaleZ) >> 7;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.c (ZZZ)Lclient!ak;
jvm::Ref<Model> GlModel::copyForEntity(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals) {
    return this->copyToTarget(shareAlpha, shareColors, shareNormals, GlModel::entityCopyTarget, GlModel::entityCopyScratch);
}

// client!td.e ()V
void GlModel::rotate180() {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] = -this->vertexX[i];
        this->vertexZ[i] = -this->vertexZ[i];
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.q ()V
void GlModel::buildIndexBuffer() {
    RT4_NOT_PORTED("GlModel.buildIndexBuffer()");
    /* Java:
    {
        if (tempBuffer.data.length < this.uniqueVertexCount * 12) {
            tempBuffer = new Buffer((this.uniqueVertexCount + 100) * 12);
        } else {
            tempBuffer.offset = 0;
        }
        int i;
        if (GlRenderer.bigEndian) {
            for (i = 0; i < this.triangleCount; i++) {
                tempBuffer.p4(this.triangleVertexA[i]);
                tempBuffer.p4(this.triangleVertexB[i]);
                tempBuffer.p4(this.triangleVertexC[i]);
            }
        } else {
            for (i = 0; i < this.triangleCount; i++) {
                tempBuffer.ip4(this.triangleVertexA[i]);
                tempBuffer.ip4(this.triangleVertexB[i]);
                tempBuffer.ip4(this.triangleVertexC[i]);
            }
        }
        if (!GlRenderer.arbVboSupported) {
            ByteBuffer directBuffer = ByteBuffer.allocateDirect(tempBuffer.offset);
            directBuffer.put(tempBuffer.data, 0, tempBuffer.offset);
            directBuffer.flip();
            this.indexBuffer.valid = true;
            this.indexBuffer.buffer = directBuffer;
            this.indexBuffer.vbo = null;
            return;
        }
        GlVertexBufferObject vbo = new GlVertexBufferObject();
        ByteBuffer buffer = ByteBuffer.wrap(tempBuffer.data, 0, tempBuffer.offset);
        vbo.setArrayBuffer(buffer);
        this.indexBuffer.valid = true;
        this.indexBuffer.buffer = null;
        this.indexBuffer.vbo = vbo;
    }
    */
}

// client!td.f (I)V
void GlModel::setAmbientIntensity(jint value) {
    this->ambient = (jshort)value;
    this->colorBuffer->valid = false;
}

// client!td.d ()Z
jboolean GlModel::hasAnimationBones() {
    if (this->boneVertices == nullptr) {
        return false;
    }
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] <<= 4;
        this->vertexY[i] <<= 4;
        this->vertexZ[i] <<= 4;
    }
    GlModel::originX = 0;
    GlModel::originY = 0;
    GlModel::originZ = 0;
    return true;
}

// client!td.a (SS)V
void GlModel::retexture(jshort oldTexture, jshort newTexture) {
    jint i = 0;
    for (i = 0; i < this->triangleCount; i++) {
        if (this->triangleTextures[i] == oldTexture) {
            this->triangleTextures[i] = newTexture;
        }
    }
    i = 0;
    jint oldSpeed = 0;
    if (oldTexture != -1) {
        i = Rasteriser::textureProvider->getTextureBrightness(oldTexture & 0xFFFF);
        oldSpeed = Rasteriser::textureProvider->getTextureSpeed(oldTexture & 0xFFFF);
    }
    jint newBrightness = 0;
    jint newSpeed = 0;
    if (newTexture != -1) {
        newBrightness = Rasteriser::textureProvider->getTextureBrightness(newTexture & 0xFFFF);
        newSpeed = Rasteriser::textureProvider->getTextureSpeed(newTexture & 0xFFFF);
    }
    if ((i != newBrightness) || (oldSpeed != newSpeed)) {
        this->colorBuffer->valid = false;
    }
}

// client!td.s ()V
void GlModel::calculateBounds() {
    jint minX = 32767;
    jint minY = 32767;
    jint minZ = 32767;
    jint maxX = -32768;
    jint maxY = -32768;
    jint maxZ = -32768;
    jint maxCylinderRadiusSquared = 0;
    jint maxSphereRadiusSquared = 0;
    for (jint i = 0; i < this->vertexCount; i++) {
        jint x = this->vertexX[i];
        jint y = this->vertexY[i];
        jint z = this->vertexZ[i];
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
        jint cylinderRadiusSquared = x * x + z * z;
        if (cylinderRadiusSquared > maxCylinderRadiusSquared) {
            maxCylinderRadiusSquared = cylinderRadiusSquared;
        }
        jint sphereRadiusSquared = x * x + z * z + y * y;
        if (sphereRadiusSquared > maxSphereRadiusSquared) {
            maxSphereRadiusSquared = sphereRadiusSquared;
        }
    }
    this->bounds->minX = (jshort)minX;
    this->bounds->maxX = (jshort)maxX;
    this->bounds->minY = (jshort)minY;
    this->bounds->maxY = (jshort)maxY;
    this->bounds->minZ = (jshort)minZ;
    this->bounds->maxZ = (jshort)maxZ;
    this->bounds->cylinderRadius = (jshort)jvm::d2i((std::sqrt((jdouble)maxCylinderRadiusSquared) + 0.99));
    std::sqrt((jdouble)maxSphereRadiusSquared);
    this->bounds->valid = true;
}

// client!td.b (SS)V
void GlModel::recolor(jshort oldColor, jshort newColor) {
    for (jint i = 0; i < this->triangleCount; i++) {
        if (this->triangleColors[i] == oldColor) {
            this->triangleColors[i] = newColor;
        }
    }
    this->colorBuffer->valid = false;
}

// client!td.a (IILclient!td;[[I[[IIII)V
void GlModel::alignToTerrain(jint type, jint blendFactor, jvm::Ref<GlModel> model, jvm::JArray<jvm::JArray<jint> > tileHeights, jvm::JArray<jvm::JArray<jint> > renderHeights, jint sceneX, jint baseHeight, jint sceneZ) {
    if (!model->bounds->valid) {
        model->calculateBounds();
    }
    jint minX = sceneX + model->bounds->minX;
    jint maxX = sceneX + model->bounds->maxX;
    jint minZ = sceneZ + model->bounds->minZ;
    jint maxZ = sceneZ + model->bounds->maxZ;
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
    jint i = 0;
    jint wx = 0;
    jint wz = 0;
    jint fracX = 0;
    jint fracZ = 0;
    jint tileX = 0;
    jint tileZ = 0;
    jint heightNW = 0;
    jint heightSW = 0;
    jint heightInterp = 0;
    if (type == 1) {
        for (i = 0; i < this->vertexCount; i++) {
            wx = this->vertexX[i] + sceneX;
            wz = this->vertexZ[i] + sceneZ;
            fracX = wx & 0x7F;
            fracZ = wz & 0x7F;
            tileX = wx >> 7;
            tileZ = wz >> 7;
            heightNW = (tileHeights[tileX][tileZ] * (128 - fracX) + tileHeights[tileX + 1][tileZ] * fracX) >> 7;
            heightSW = (tileHeights[tileX][tileZ + 1] * (128 - fracX) + tileHeights[tileX + 1][tileZ + 1] * fracX) >> 7;
            heightInterp = (heightNW * (128 - fracZ) + heightSW * fracZ) >> 7;
            this->vertexY[i] = this->vertexY[i] + heightInterp - baseHeight;
        }
    } else {
        jint heightSW2 = 0;
        jint interpHeight = 0;
        if (type == 2) {
            jshort minBoundsY = model->bounds->minY;
            for (wx = 0; wx < this->vertexCount; wx++) {
                wz = jvm::idiv((this->vertexY[wx] << 16), minBoundsY);
                if (wz < blendFactor) {
                    fracX = this->vertexX[wx] + sceneX;
                    fracZ = this->vertexZ[wx] + sceneZ;
                    tileX = fracX & 0x7F;
                    tileZ = fracZ & 0x7F;
                    heightNW = fracX >> 7;
                    heightSW = fracZ >> 7;
                    heightInterp = (tileHeights[heightNW][heightSW] * (128 - tileX) + tileHeights[heightNW + 1][heightSW] * tileX) >> 7;
                    heightSW2 = (tileHeights[heightNW][heightSW + 1] * (128 - tileX) + tileHeights[heightNW + 1][heightSW + 1] * tileX) >> 7;
                    interpHeight = (heightInterp * (128 - tileZ) + heightSW2 * tileZ) >> 7;
                    this->vertexY[wx] += jvm::idiv((interpHeight - baseHeight) * (blendFactor - wz), blendFactor);
                }
            }
        } else if (type == 3) {
            i = (blendFactor & 0xFF) * 4;
            wx = ((blendFactor >> 8) & 0xFF) * 4;
            this->alignToTerrain(tileHeights, sceneX, baseHeight, sceneZ, i, wx);
        } else if (type == 4) {
            i = model->bounds->maxY - model->bounds->minY;
            for (wx = 0; wx < this->vertexCount; wx++) {
                wz = this->vertexX[wx] + sceneX;
                fracX = this->vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightNW = fracX >> 7;
                heightSW = (renderHeights[tileZ][heightNW] * (128 - fracZ) + renderHeights[tileZ + 1][heightNW] * fracZ) >> 7;
                heightInterp = (renderHeights[tileZ][heightNW + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightNW + 1] * fracZ) >> 7;
                heightSW2 = (heightSW * (128 - tileX) + heightInterp * tileX) >> 7;
                this->vertexY[wx] = this->vertexY[wx] + heightSW2 + i - baseHeight;
            }
        } else if (type == 5) {
            i = model->bounds->maxY - model->bounds->minY;
            for (wx = 0; wx < this->vertexCount; wx++) {
                wz = this->vertexX[wx] + sceneX;
                fracX = this->vertexZ[wx] + sceneZ;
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
                jint heightDiff = heightSW2 - interpHeight;
                this->vertexY[wx] = ((jvm::idiv((this->vertexY[wx] << 8), i) * heightDiff) >> 8) - (baseHeight - heightSW2);
            }
        }
    }
    this->vertexBuffer->valid = false;
    this->bounds->valid = false;
}

// client!td.a (ZZZZZZZ)V
void GlModel::uploadBuffers(jboolean releaseVertices, jboolean releaseColors, jboolean releaseNormals, jboolean buildIndex, jboolean releaseBones, jboolean pack) {
    if (this->updateFlags != 0) {
        throw jvm::IllegalArgumentException();
    } else if (this->uniqueVertexCount != 0) {
        if (pack) {
            jboolean needsColorUpdate = !this->colorBuffer->valid && (releaseColors || (releaseNormals && !Preferences::highDetailLighting));
            this->packInterleavedVertexData(false, !this->vertexBuffer->valid && releaseVertices, needsColorUpdate, this->normalsBuffer != nullptr && !this->normalsBuffer->valid && releaseNormals, !this->texCoordBuffer->valid);
            if (!this->indexBuffer->valid && buildIndex && releaseColors) {
                this->buildIndexBuffer();
            }
        }
        if (releaseVertices) {
            if (this->vertexBuffer->valid) {
                if (!this->bounds->valid) {
                    this->calculateBounds();
                }
                this->vertexX = nullptr;
                this->vertexY = nullptr;
                this->vertexZ = nullptr;
                this->vertexLookup = nullptr;
                this->vertexOffsets = nullptr;
            } else {
                this->deferredReleaseFlags = (jbyte)(this->deferredReleaseFlags | 0x1);
            }
        }
        if (releaseColors) {
            if (this->colorBuffer->valid) {
                this->triangleColors = nullptr;
                this->triangleAlpha = nullptr;
            } else {
                this->deferredReleaseFlags = (jbyte)(this->deferredReleaseFlags | 0x2);
            }
        }
        if (releaseNormals && Preferences::highDetailLighting) {
            if (this->normalsBuffer->valid) {
                this->normalX = nullptr;
                this->normalY = nullptr;
                this->normalZ = nullptr;
                this->normalMagnitude = nullptr;
            } else {
                this->deferredReleaseFlags = (jbyte)(this->deferredReleaseFlags | 0x4);
            }
        }
        if (this->texCoordBuffer->valid) {
            this->vertexS = nullptr;
            this->vertexT = nullptr;
        } else {
            this->deferredReleaseFlags = (jbyte)(this->deferredReleaseFlags | 0x8);
        }
        if (buildIndex && releaseColors) {
            if (this->indexBuffer->valid && this->colorBuffer->valid) {
                this->triangleVertexA = nullptr;
                this->triangleVertexB = nullptr;
                this->triangleVertexC = nullptr;
            } else {
                this->deferredReleaseFlags = (jbyte)(this->deferredReleaseFlags | 0x10);
            }
        }
        if (releaseBones) {
            this->vertexBones = nullptr;
            this->triangleBones = nullptr;
            this->boneVertices = nullptr;
            this->boneTriangles = nullptr;
        }
    }
}

// client!td.a (ZZZZZ)V
void GlModel::packInterleavedVertexData(jboolean useVbo, jboolean packVertices, jboolean packColors, jboolean packNormals, jboolean packTexCoords) {
    RT4_NOT_PORTED("GlModel.packInterleavedVertexData(boolean, boolean, boolean, boolean, boolean)");
    /* Java:
    {
        int stride = 0;
        if (packVertices) {
            this.vertexBuffer.pointer = 0;
            stride += 12;
        }
        if (packColors) {
            this.colorBuffer.pointer = stride;
            stride += 4;
        }
        if (packNormals) {
            this.normalsBuffer.pointer = stride;
            stride += 12;
        }
        if (packTexCoords) {
            this.texCoordBuffer.pointer = stride;
            stride += 8;
        }
        if (stride == 0) {
            return;
        }
        if (tempBuffer.data.length < this.uniqueVertexCount * stride) {
            tempBuffer = new Buffer((this.uniqueVertexCount + 100) * stride);
        } else {
            tempBuffer.offset = 0;
        }
        int i;
        int bitsX;
        int bitsY;
        int bitsZ;
        int startOff;
        int endOff;
        int oi;
        if (packVertices) {
            int uniqueIdx;
            if (GlRenderer.bigEndian) {
                for (i = 0; i < this.vertexCount; i++) {
                    bitsX = Float.floatToRawIntBits((float) this.vertexX[i]);
                    bitsY = Float.floatToRawIntBits((float) this.vertexY[i]);
                    bitsZ = Float.floatToRawIntBits((float) this.vertexZ[i]);
                    startOff = this.vertexOffsets[i];
                    endOff = this.vertexOffsets[i + 1];
                    for (oi = startOff; oi < endOff; oi++) {
                        uniqueIdx = this.vertexLookup[oi] - 1;
                        if (uniqueIdx == -1) {
                            break;
                        }
                        tempBuffer.offset = uniqueIdx * stride;
                        tempBuffer.p4(bitsX);
                        tempBuffer.p4(bitsY);
                        tempBuffer.p4(bitsZ);
                    }
                }
            } else {
                for (i = 0; i < this.vertexCount; i++) {
                    bitsX = Float.floatToRawIntBits((float) this.vertexX[i]);
                    bitsY = Float.floatToRawIntBits((float) this.vertexY[i]);
                    bitsZ = Float.floatToRawIntBits((float) this.vertexZ[i]);
                    startOff = this.vertexOffsets[i];
                    endOff = this.vertexOffsets[i + 1];
                    for (oi = startOff; oi < endOff; oi++) {
                        uniqueIdx = this.vertexLookup[oi] - 1;
                        if (uniqueIdx == -1) {
                            break;
                        }
                        tempBuffer.offset = uniqueIdx * stride;
                        tempBuffer.ip4(bitsX);
                        tempBuffer.ip4(bitsY);
                        tempBuffer.ip4(bitsZ);
                    }
                }
            }
        }
        if (packColors) {
            if (Preferences.highDetailLighting) {
                for (i = 0; i < this.triangleCount; i++) {
                    bitsX = packColorToRGBA(this.triangleColors[i], this.triangleTextures[i], this.ambient, this.triangleAlpha[i]);
                    tempBuffer.offset = this.colorBuffer.pointer + this.triangleVertexA[i] * stride;
                    tempBuffer.p4(bitsX);
                    tempBuffer.offset = this.colorBuffer.pointer + this.triangleVertexB[i] * stride;
                    tempBuffer.p4(bitsX);
                    tempBuffer.offset = this.colorBuffer.pointer + this.triangleVertexC[i] * stride;
                    tempBuffer.p4(bitsX);
                }
            } else {
                i = (int) FogManager.light0Position[0];
                bitsX = (int) FogManager.light0Position[1];
                bitsY = (int) FogManager.light0Position[2];
                bitsZ = (int) Math.sqrt(i * i + bitsX * bitsX + bitsY * bitsY);
                startOff = (int) ((float) this.ambient * 1.3F);
                endOff = this.contrast * bitsZ >> 8;
                for (oi = 0; oi < this.triangleCount; oi++) {
                    short vertA = this.triangleVertexA[oi];
                    short magA = this.normalMagnitude[vertA];
                    int lightnessA;
                    if (magA < 0) {
                        lightnessA = -magA - 1;
                    } else {
                        if (magA == 0) {
                            lightnessA = startOff + (i * this.normalX[vertA] + bitsX * this.normalY[vertA] + bitsY * this.normalZ[vertA]) / (endOff + endOff / 2);
                        } else {
                            lightnessA = startOff + (i * this.normalX[vertA] + bitsX * this.normalY[vertA] + bitsY * this.normalZ[vertA]) / (endOff * magA);
                        }
                        if (lightnessA < 0) {
                            lightnessA = 0;
                        } else if (lightnessA > 16384) {
                            lightnessA = 16384;
                        }
                        this.normalMagnitude[vertA] = (short) (-lightnessA - 1);
                    }
                    short vertB = this.triangleVertexB[oi];
                    short magB = this.normalMagnitude[vertB];
                    int lightnessB;
                    if (magB < 0) {
                        lightnessB = -magB - 1;
                    } else {
                        if (magB == 0) {
                            lightnessB = startOff + (i * this.normalX[vertB] + bitsX * this.normalY[vertB] + bitsY * this.normalZ[vertB]) / (endOff + endOff / 2);
                        } else {
                            lightnessB = startOff + (i * this.normalX[vertB] + bitsX * this.normalY[vertB] + bitsY * this.normalZ[vertB]) / (endOff * magB);
                        }
                        if (lightnessB < 0) {
                            lightnessB = 0;
                        } else if (lightnessB > 16384) {
                            lightnessB = 16384;
                        }
                        this.normalMagnitude[vertB] = (short) (-lightnessB - 1);
                    }
                    short vertC = this.triangleVertexC[oi];
                    short magC = this.normalMagnitude[vertC];
                    int lightnessC;
                    if (magC < 0) {
                        lightnessC = -magC - 1;
                    } else {
                        if (magC == 0) {
                            lightnessC = startOff + (i * this.normalX[vertC] + bitsX * this.normalY[vertC] + bitsY * this.normalZ[vertC]) / (endOff + endOff / 2);
                        } else {
                            lightnessC = startOff + (i * this.normalX[vertC] + bitsX * this.normalY[vertC] + bitsY * this.normalZ[vertC]) / (endOff * magC);
                        }
                        if (lightnessC < 0) {
                            lightnessC = 0;
                        } else if (lightnessC > 16384) {
                            lightnessC = 16384;
                        }
                        this.normalMagnitude[vertC] = (short) (-lightnessC - 1);
                    }
                    int colorA = packColorToRGBA(this.triangleColors[oi], this.triangleTextures[oi], lightnessA, this.triangleAlpha[oi]);
                    int colorB = packColorToRGBA(this.triangleColors[oi], this.triangleTextures[oi], lightnessB, this.triangleAlpha[oi]);
                    int colorC = packColorToRGBA(this.triangleColors[oi], this.triangleTextures[oi], lightnessC, this.triangleAlpha[oi]);
                    tempBuffer.offset = this.colorBuffer.pointer + vertA * stride;
                    tempBuffer.p4(colorA);
                    tempBuffer.offset = this.colorBuffer.pointer + vertB * stride;
                    tempBuffer.p4(colorB);
                    tempBuffer.offset = this.colorBuffer.pointer + vertC * stride;
                    tempBuffer.p4(colorC);
                }
                this.normalX = null;
                this.normalY = null;
                this.normalZ = null;
            }
        }
        if (packNormals) {
            float normalScale = 3.0F / (float) this.contrast;
            float normalScaleZero = 3.0F / (float) (this.contrast + this.contrast / 2);
            tempBuffer.offset = this.normalsBuffer.pointer;
            short magnitude;
            float adjustedScale;
            if (GlRenderer.bigEndian) {
                for (bitsY = 0; bitsY < this.uniqueVertexCount; bitsY++) {
                    magnitude = this.normalMagnitude[bitsY];
                    if (magnitude == 0) {
                        tempBuffer.pFloat((float) this.normalX[bitsY] * normalScaleZero);
                        tempBuffer.pFloat((float) this.normalY[bitsY] * normalScaleZero);
                        tempBuffer.pFloat((float) this.normalZ[bitsY] * normalScaleZero);
                    } else {
                        adjustedScale = normalScale / (float) magnitude;
                        tempBuffer.pFloat((float) this.normalX[bitsY] * adjustedScale);
                        tempBuffer.pFloat((float) this.normalY[bitsY] * adjustedScale);
                        tempBuffer.pFloat((float) this.normalZ[bitsY] * adjustedScale);
                    }
                    tempBuffer.offset += stride - 12;
                }
            } else {
                for (bitsY = 0; bitsY < this.uniqueVertexCount; bitsY++) {
                    magnitude = this.normalMagnitude[bitsY];
                    if (magnitude == 0) {
                        tempBuffer.gFloat((float) this.normalX[bitsY] * normalScaleZero);
                        tempBuffer.gFloat((float) this.normalY[bitsY] * normalScaleZero);
                        tempBuffer.gFloat((float) this.normalZ[bitsY] * normalScaleZero);
                    } else {
                        adjustedScale = normalScale / (float) magnitude;
                        tempBuffer.gFloat((float) this.normalX[bitsY] * adjustedScale);
                        tempBuffer.gFloat((float) this.normalY[bitsY] * adjustedScale);
                        tempBuffer.gFloat((float) this.normalZ[bitsY] * adjustedScale);
                    }
                    tempBuffer.offset += stride - 12;
                }
            }
        }
        if (packTexCoords) {
            tempBuffer.offset = this.texCoordBuffer.pointer;
            if (GlRenderer.bigEndian) {
                for (i = 0; i < this.uniqueVertexCount; i++) {
                    tempBuffer.pFloat(this.vertexS[i]);
                    tempBuffer.pFloat(this.vertexT[i]);
                    tempBuffer.offset += stride - 8;
                }
            } else {
                for (i = 0; i < this.uniqueVertexCount; i++) {
                    tempBuffer.gFloat(this.vertexS[i]);
                    tempBuffer.gFloat(this.vertexT[i]);
                    tempBuffer.offset += stride - 8;
                }
            }
        }
        tempBuffer.offset = stride * this.uniqueVertexCount;
        ByteBuffer byteBuffer;
        if (useVbo) {
            if (arbVboSupported) {
                byteBuffer = ByteBuffer.wrap(tempBuffer.data, 0, tempBuffer.offset);
                if (this.interleavedVbo == null) {
                    this.interleavedVbo = new GlVertexBufferObject(true);
                    this.interleavedVbo.setArrayBuffer(byteBuffer);
                } else {
                    this.interleavedVbo.updateArrayBuffer(byteBuffer);
                }
                if (packVertices) {
                    this.vertexBuffer.valid = true;
                    this.vertexBuffer.buffer = null;
                    this.vertexBuffer.vbo = this.interleavedVbo;
                    this.vertexBuffer.stride = stride;
                }
                if (packColors) {
                    this.colorBuffer.valid = true;
                    this.colorBuffer.buffer = null;
                    this.colorBuffer.vbo = this.interleavedVbo;
                    this.colorBuffer.stride = stride;
                }
                if (packNormals) {
                    this.normalsBuffer.valid = true;
                    this.normalsBuffer.buffer = null;
                    this.normalsBuffer.vbo = this.interleavedVbo;
                    this.normalsBuffer.stride = stride;
                }
                if (packTexCoords) {
                    this.texCoordBuffer.valid = true;
                    this.texCoordBuffer.buffer = null;
                    this.texCoordBuffer.vbo = this.interleavedVbo;
                    this.texCoordBuffer.stride = stride;
                }
            } else {
                if (aByteBuffer9 == null || aByteBuffer9.capacity() < tempBuffer.offset) {
                    aByteBuffer9 = ByteBuffer.allocateDirect(tempBuffer.offset + stride * 100);
                } else {
                    aByteBuffer9.clear();
                }
                aByteBuffer9.put(tempBuffer.data, 0, tempBuffer.offset);
                aByteBuffer9.flip();
                if (packVertices) {
                    this.vertexBuffer.valid = true;
                    this.vertexBuffer.buffer = aByteBuffer9;
                    this.vertexBuffer.vbo = null;
                    this.vertexBuffer.stride = stride;
                }
                if (packColors) {
                    this.colorBuffer.valid = true;
                    this.colorBuffer.buffer = aByteBuffer9;
                    this.vertexBuffer.vbo = null;
                    this.colorBuffer.stride = stride;
                }
                if (packNormals) {
                    this.normalsBuffer.valid = true;
                    this.normalsBuffer.buffer = aByteBuffer9;
                    this.normalsBuffer.vbo = null;
                    this.normalsBuffer.stride = stride;
                }
                if (packTexCoords) {
                    this.texCoordBuffer.valid = true;
                    this.texCoordBuffer.buffer = aByteBuffer9;
                    this.texCoordBuffer.vbo = null;
                    this.texCoordBuffer.stride = stride;
                }
            }
        } else if (GlRenderer.arbVboSupported) {
            GlVertexBufferObject vbo = new GlVertexBufferObject();
            ByteBuffer wrappedBuffer = ByteBuffer.wrap(tempBuffer.data, 0, tempBuffer.offset);
            vbo.setArrayBuffer(wrappedBuffer);
            if (packVertices) {
                this.vertexBuffer.valid = true;
                this.vertexBuffer.buffer = null;
                this.vertexBuffer.vbo = vbo;
                this.vertexBuffer.stride = stride;
            }
            if (packColors) {
                this.colorBuffer.valid = true;
                this.colorBuffer.buffer = null;
                this.colorBuffer.vbo = vbo;
                this.colorBuffer.stride = stride;
            }
            if (packNormals) {
                this.normalsBuffer.valid = true;
                this.normalsBuffer.buffer = null;
                this.normalsBuffer.vbo = vbo;
                this.normalsBuffer.stride = stride;
            }
            if (packTexCoords) {
                this.texCoordBuffer.valid = true;
                this.texCoordBuffer.buffer = null;
                this.texCoordBuffer.vbo = vbo;
                this.texCoordBuffer.stride = stride;
            }
        } else {
            byteBuffer = ByteBuffer.allocateDirect(tempBuffer.offset);
            byteBuffer.put(tempBuffer.data, 0, tempBuffer.offset);
            byteBuffer.flip();
            if (packVertices) {
                this.vertexBuffer.valid = true;
                this.vertexBuffer.buffer = byteBuffer;
                this.vertexBuffer.vbo = null;
                this.vertexBuffer.stride = stride;
            }
            if (packColors) {
                this.colorBuffer.valid = true;
                this.colorBuffer.buffer = byteBuffer;
                this.vertexBuffer.vbo = null;
                this.colorBuffer.stride = stride;
            }
            if (packNormals) {
                this.normalsBuffer.valid = true;
                this.normalsBuffer.buffer = byteBuffer;
                this.normalsBuffer.vbo = null;
                this.normalsBuffer.stride = stride;
            }
            if (packTexCoords) {
                this.texCoordBuffer.valid = true;
                this.texCoordBuffer.buffer = byteBuffer;
                this.texCoordBuffer.vbo = null;
                this.texCoordBuffer.stride = stride;
            }
        }
    }
    */
}

// client!td.a (ZZZLclient!td;Lclient!td;)Lclient!ak;
jvm::Ref<Model> GlModel::copyToTarget(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals, jvm::Ref<GlModel> target, jvm::Ref<GlModel> scratch) {
    target->vertexCount = this->vertexCount;
    target->uniqueVertexCount = this->uniqueVertexCount;
    target->triangleCount = this->triangleCount;
    target->ambient = this->ambient;
    target->contrast = this->contrast;
    target->updateFlags = (jbyte)((shareAlpha && shareColors ? 0 : 2) | 0x1 | (shareNormals ? 0 : 4));
    if ((target->vertexX == nullptr) || (target->vertexX.length() < this->vertexCount)) {
        target->vertexX = jvm::JArray<jint>(this->vertexCount + 100);
        target->vertexY = jvm::JArray<jint>(this->vertexCount + 100);
        target->vertexZ = jvm::JArray<jint>(this->vertexCount + 100);
    }
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        target->vertexX[i] = this->vertexX[i];
        target->vertexY[i] = this->vertexY[i];
        target->vertexZ[i] = this->vertexZ[i];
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
        target->triangleAlpha = this->triangleAlpha;
    } else {
        if ((scratch->triangleAlpha == nullptr) || (scratch->triangleAlpha.length() < this->triangleCount)) {
            scratch->triangleAlpha = jvm::JArray<jbyte>(this->triangleCount + 100);
        }
        target->triangleAlpha = scratch->triangleAlpha;
        for (i = 0; i < this->triangleCount; i++) {
            target->triangleAlpha[i] = this->triangleAlpha[i];
        }
    }
    if (shareColors) {
        target->triangleColors = this->triangleColors;
    } else {
        if ((scratch->triangleColors == nullptr) || (scratch->triangleColors.length() < this->triangleCount)) {
            scratch->triangleColors = jvm::JArray<jshort>(this->triangleCount + 100);
        }
        target->triangleColors = scratch->triangleColors;
        for (i = 0; i < this->triangleCount; i++) {
            target->triangleColors[i] = this->triangleColors[i];
        }
    }
    if (shareAlpha && shareColors) {
        target->colorBuffer = this->colorBuffer;
    } else {
        if (scratch->colorBuffer == nullptr) {
            scratch->colorBuffer = jvm::jnew<GlBuffer>();
        }
        target->colorBuffer = scratch->colorBuffer;
        target->colorBuffer->valid = false;
    }
    if (shareNormals || (this->normalX == nullptr)) {
        target->normalX = this->normalX;
        target->normalY = this->normalY;
        target->normalZ = this->normalZ;
        target->normalMagnitude = this->normalMagnitude;
        target->normalsBuffer = this->normalsBuffer;
    } else {
        if ((scratch->normalX == nullptr) || (scratch->normalX.length() < this->uniqueVertexCount)) {
            scratch->normalX = jvm::JArray<jshort>(this->uniqueVertexCount + 100);
            scratch->normalY = jvm::JArray<jshort>(this->uniqueVertexCount + 100);
            scratch->normalZ = jvm::JArray<jshort>(this->uniqueVertexCount + 100);
            scratch->normalMagnitude = jvm::JArray<jshort>(this->uniqueVertexCount + 100);
        }
        target->normalX = scratch->normalX;
        target->normalY = scratch->normalY;
        target->normalZ = scratch->normalZ;
        target->normalMagnitude = scratch->normalMagnitude;
        for (i = 0; i < this->uniqueVertexCount; i++) {
            target->normalX[i] = this->normalX[i];
            target->normalY[i] = this->normalY[i];
            target->normalZ[i] = this->normalZ[i];
            target->normalMagnitude[i] = this->normalMagnitude[i];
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
    target->vertexS = this->vertexS;
    target->vertexT = this->vertexT;
    target->vertexBones = this->vertexBones;
    target->boneVertices = this->boneVertices;
    target->triangleVertexA = this->triangleVertexA;
    target->triangleVertexB = this->triangleVertexB;
    target->triangleVertexC = this->triangleVertexC;
    target->triangleTextures = this->triangleTextures;
    target->triangleBones = this->triangleBones;
    target->boneTriangles = this->boneTriangles;
    target->texCoordBuffer = this->texCoordBuffer;
    target->indexBuffer = this->indexBuffer;
    target->textureGroupOffsets = this->textureGroupOffsets;
    target->vertexLookup = this->vertexLookup;
    target->vertexOffsets = this->vertexOffsets;
    target->pickable = this->pickable;
    target->vertexSources = this->vertexSources;
    target->triangleSources = this->triangleSources;
    return target;
}

// client!td.a (III)Lclient!th;
jvm::Ref<Entity> GlModel::createModel() {
    this->mergeable = false;
    if (this->recoloring != nullptr) {
        this->normalX = this->recoloring->recolorSrc;
        this->normalY = this->recoloring->recolorDst;
        this->normalZ = this->recoloring->retextureSrc;
        this->normalMagnitude = this->recoloring->retextureDst;
        this->recoloring = nullptr;
    }
    return jvm::Ref<Entity>(this);
}

// client!td.t ()I
jint GlModel::getDiffuseIntensity() {
    return (jint)this->contrast;
}

// client!td.u ()V
void GlModel::rotateCounterClockwiseAll() {
    if (this->normalX == nullptr) {
        this->rotateCounterClockwise();
        return;
    }
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        jint temp = this->vertexX[i];
        this->vertexX[i] = this->vertexZ[i];
        this->vertexZ[i] = -temp;
    }
    for (i = 0; i < this->uniqueVertexCount; i++) {
        jshort tempN = this->normalX[i];
        this->normalX[i] = this->normalZ[i];
        this->normalZ[i] = (jshort)(-tempN);
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
    if (this->normalsBuffer != nullptr) {
        this->normalsBuffer->valid = false;
    }
}

// client!td.a (ZZZZZZZZZZZ)Lclient!td;
jvm::Ref<GlModel> GlModel::deepCopy(jboolean shareXZ, jboolean shareY, jboolean shareColors, jboolean shareAlpha, jboolean shareNormals, jboolean shareNormalsValid, jboolean shareColorBuffer, jboolean shareTriangles, jboolean shareTextures) {
    jvm::Ref<GlModel> model = jvm::jnew<GlModel>();
    model->vertexCount = this->vertexCount;
    model->uniqueVertexCount = this->uniqueVertexCount;
    model->triangleCount = this->triangleCount;
    if (shareXZ) {
        model->vertexX = this->vertexX;
        model->vertexZ = this->vertexZ;
    } else {
        model->vertexX = ArrayUtils::copyOfNullable(this->vertexX);
        model->vertexZ = ArrayUtils::copyOfNullable(this->vertexZ);
    }
    if (shareY) {
        model->vertexY = this->vertexY;
    } else {
        model->vertexY = ArrayUtils::copyOfNullable(this->vertexY);
    }
    if (shareXZ && shareY) {
        model->vertexBuffer = this->vertexBuffer;
        model->bounds = this->bounds;
    } else {
        model->vertexBuffer = jvm::jnew<GlBuffer>();
        model->bounds = jvm::jnew<GlBoundingBox>();
    }
    if (shareColors) {
        model->triangleColors = this->triangleColors;
    } else {
        model->triangleColors = ArrayUtils::copyOfNullable(this->triangleColors);
    }
    model->triangleAlpha = this->triangleAlpha;
    if (shareColors && shareAlpha && ((shareColorBuffer && shareNormals) || Preferences::highDetailLighting)) {
        model->colorBuffer = this->colorBuffer;
    } else {
        model->colorBuffer = jvm::jnew<GlBuffer>();
    }
    if (shareNormals) {
        model->normalX = this->normalX;
        model->normalY = this->normalY;
        model->normalZ = this->normalZ;
        model->normalMagnitude = this->normalMagnitude;
    } else {
        model->normalX = ArrayUtils::copyOfNullable(this->normalX);
        model->normalY = ArrayUtils::copyOfNullable(this->normalY);
        model->normalZ = ArrayUtils::copyOfNullable(this->normalZ);
        model->normalMagnitude = ArrayUtils::copyOfNullable(this->normalMagnitude);
    }
    if (!Preferences::highDetailLighting) {
        model->normalsBuffer = nullptr;
    } else if (shareNormals && shareNormalsValid && shareColorBuffer) {
        model->normalsBuffer = this->normalsBuffer;
    } else {
        model->normalsBuffer = jvm::jnew<GlBuffer>();
    }
    model->vertexS = this->vertexS;
    model->vertexT = this->vertexT;
    model->texCoordBuffer = this->texCoordBuffer;
    if (shareTriangles) {
        model->triangleVertexA = this->triangleVertexA;
        model->triangleVertexB = this->triangleVertexB;
        model->triangleVertexC = this->triangleVertexC;
        model->indexBuffer = this->indexBuffer;
    } else {
        model->triangleVertexA = ArrayUtils::copyOfNullable(this->triangleVertexA);
        model->triangleVertexB = ArrayUtils::copyOfNullable(this->triangleVertexB);
        model->triangleVertexC = ArrayUtils::copyOfNullable(this->triangleVertexC);
        model->indexBuffer = jvm::jnew<GlBuffer>();
    }
    if (shareTextures) {
        model->triangleTextures = this->triangleTextures;
    } else {
        model->triangleTextures = ArrayUtils::copyOfNullable(this->triangleTextures);
    }
    model->vertexBones = this->vertexBones;
    model->boneVertices = this->boneVertices;
    model->triangleBones = this->triangleBones;
    model->boneTriangles = this->boneTriangles;
    model->textureGroupOffsets = this->textureGroupOffsets;
    model->vertexLookup = this->vertexLookup;
    model->vertexOffsets = this->vertexOffsets;
    model->ambient = this->ambient;
    model->contrast = this->contrast;
    model->vertexSources = this->vertexSources;
    model->triangleSources = this->triangleSources;
    return model;
}

// client!td.i ()V
void GlModel::rotateCounterClockwise() {
    for (jint i = 0; i < this->vertexCount; i++) {
        jint temp = this->vertexX[i];
        this->vertexX[i] = this->vertexZ[i];
        this->vertexZ[i] = -temp;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.a (IIIIIIII)Z
jboolean GlModel::pointWithinTriangle(jint pointX, jint pointY, jint y0, jint y1, jint y2, jint x0, jint x1, jint x2) {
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

// client!td.j ()I
jint GlModel::getLengthXZ() {
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    return (jint)this->bounds->cylinderRadius;
}

// client!td.a (I[IIIIZ)V
void GlModel::transformBone(jint transformType, jvm::JArray<jint> labels, jint transformX, jint transformY, jint transformZ, jboolean delayed) {
    jint labelCount = labels.length();
    jint count = 0;
    jint i = 0;
    jint j = 0;
    jint vertIdx = 0;
    jint scaledX = 0;
    jint scaledY = 0;
    jint scaledZ = 0;
    if (transformType == 0) {
        scaledX = transformX << 4;
        scaledY = transformY << 4;
        scaledZ = transformZ << 4;
        count = 0;
        GlModel::originX = 0;
        GlModel::originY = 0;
        GlModel::originZ = 0;
        for (i = 0; i < labelCount; i++) {
            jint label = labels[i];
            if (label < this->boneVertices.length()) {
                jvm::JArray<jint> boneVerts = this->boneVertices[label];
                for (j = 0; j < boneVerts.length(); j++) {
                    vertIdx = boneVerts[j];
                    GlModel::originX += this->vertexX[vertIdx];
                    GlModel::originY += this->vertexY[vertIdx];
                    GlModel::originZ += this->vertexZ[vertIdx];
                    count++;
                }
            }
        }
        if (count > 0) {
            GlModel::originX = jvm::idiv(GlModel::originX, count) + scaledX;
            GlModel::originY = jvm::idiv(GlModel::originY, count) + scaledY;
            GlModel::originZ = jvm::idiv(GlModel::originZ, count) + scaledZ;
        } else {
            GlModel::originX = scaledX;
            GlModel::originY = scaledY;
            GlModel::originZ = scaledZ;
        }
        return;
    }
    jvm::JArray<jint> verts;
    jint k = 0;
    if (transformType == 1) {
        scaledX = transformX << 4;
        scaledY = transformY << 4;
        scaledZ = transformZ << 4;
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                verts = this->boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    this->vertexX[j] += scaledX;
                    this->vertexY[j] += scaledY;
                    this->vertexZ[j] += scaledZ;
                }
            }
        }
        return;
    }
    jint cosAngle = 0;
    jint temp = 0;
    jint lookupIdx = 0;
    if (transformType == 2) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                verts = this->boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    this->vertexX[j] -= GlModel::originX;
                    this->vertexY[j] -= GlModel::originY;
                    this->vertexZ[j] -= GlModel::originZ;
                    if (transformZ != 0) {
                        vertIdx = MathUtils::sin[transformZ];
                        cosAngle = MathUtils::cos[transformZ];
                        temp = (this->vertexY[j] * vertIdx + this->vertexX[j] * cosAngle + 32767) >> 16;
                        this->vertexY[j] = (this->vertexY[j] * cosAngle + 32767 - this->vertexX[j] * vertIdx) >> 16;
                        this->vertexX[j] = temp;
                    }
                    if (transformX != 0) {
                        vertIdx = MathUtils::sin[transformX];
                        cosAngle = MathUtils::cos[transformX];
                        temp = (this->vertexY[j] * cosAngle + 32767 - this->vertexZ[j] * vertIdx) >> 16;
                        this->vertexZ[j] = (this->vertexY[j] * vertIdx + this->vertexZ[j] * cosAngle + 32767) >> 16;
                        this->vertexY[j] = temp;
                    }
                    if (transformY != 0) {
                        vertIdx = MathUtils::sin[transformY];
                        cosAngle = MathUtils::cos[transformY];
                        temp = (this->vertexZ[j] * vertIdx + this->vertexX[j] * cosAngle + 32767) >> 16;
                        this->vertexZ[j] = (this->vertexZ[j] * cosAngle + 32767 - this->vertexX[j] * vertIdx) >> 16;
                        this->vertexX[j] = temp;
                    }
                    this->vertexX[j] += GlModel::originX;
                    this->vertexY[j] += GlModel::originY;
                    this->vertexZ[j] += GlModel::originZ;
                }
            }
        }
        if (delayed && this->normalX != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneVertices.length()) {
                    verts = this->boneVertices[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        vertIdx = this->vertexOffsets[j];
                        cosAngle = this->vertexOffsets[j + 1];
                        for (temp = vertIdx; temp < cosAngle; temp++) {
                            lookupIdx = this->vertexLookup[temp] - 1;
                            if (lookupIdx == -1) {
                                break;
                            }
                            jint sinAngle = 0;
                            jint cosAngle2 = 0;
                            jint rotResult = 0;
                            if (transformZ != 0) {
                                sinAngle = MathUtils::sin[transformZ];
                                cosAngle2 = MathUtils::cos[transformZ];
                                rotResult = (this->normalY[lookupIdx] * sinAngle + this->normalX[lookupIdx] * cosAngle2 + 32767) >> 16;
                                this->normalY[lookupIdx] = (jshort)((this->normalY[lookupIdx] * cosAngle2 + 32767 - this->normalX[lookupIdx] * sinAngle) >> 16);
                                this->normalX[lookupIdx] = (jshort)rotResult;
                            }
                            if (transformX != 0) {
                                sinAngle = MathUtils::sin[transformX];
                                cosAngle2 = MathUtils::cos[transformX];
                                rotResult = (this->normalY[lookupIdx] * cosAngle2 + 32767 - this->normalZ[lookupIdx] * sinAngle) >> 16;
                                this->normalZ[lookupIdx] = (jshort)((this->normalY[lookupIdx] * sinAngle + this->normalZ[lookupIdx] * cosAngle2 + 32767) >> 16);
                                this->normalY[lookupIdx] = (jshort)rotResult;
                            }
                            if (transformY != 0) {
                                sinAngle = MathUtils::sin[transformY];
                                cosAngle2 = MathUtils::cos[transformY];
                                rotResult = (this->normalZ[lookupIdx] * sinAngle + this->normalX[lookupIdx] * cosAngle2 + 32767) >> 16;
                                this->normalZ[lookupIdx] = (jshort)((this->normalZ[lookupIdx] * cosAngle2 + 32767 - this->normalX[lookupIdx] * sinAngle) >> 16);
                                this->normalX[lookupIdx] = (jshort)rotResult;
                            }
                        }
                    }
                }
            }
            if (this->normalsBuffer != nullptr) {
                this->normalsBuffer->valid = false;
            }
        }
    } else if (transformType == 3) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                verts = this->boneVertices[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    this->vertexX[j] -= GlModel::originX;
                    this->vertexY[j] -= GlModel::originY;
                    this->vertexZ[j] -= GlModel::originZ;
                    this->vertexX[j] = (this->vertexX[j] * transformX) >> 7;
                    this->vertexY[j] = (this->vertexY[j] * transformY) >> 7;
                    this->vertexZ[j] = (this->vertexZ[j] * transformZ) >> 7;
                    this->vertexX[j] += GlModel::originX;
                    this->vertexY[j] += GlModel::originY;
                    this->vertexZ[j] += GlModel::originZ;
                }
            }
        }
    } else if (transformType == 5) {
        if (this->boneTriangles != nullptr && this->triangleAlpha != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneTriangles.length()) {
                    verts = this->boneTriangles[i];
                    for (k = 0; k < verts.length(); k++) {
                        j = verts[k];
                        vertIdx = (this->triangleAlpha[j] & 0xFF) + transformX * 8;
                        if (vertIdx < 0) {
                            vertIdx = 0;
                        } else if (vertIdx > 255) {
                            vertIdx = 255;
                        }
                        this->triangleAlpha[j] = (jbyte)vertIdx;
                    }
                    if (verts.length() > 0) {
                        this->colorBuffer->valid = false;
                    }
                }
            }
        }
    } else if (transformType == 7 && this->boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneTriangles.length()) {
                verts = this->boneTriangles[i];
                for (k = 0; k < verts.length(); k++) {
                    j = verts[k];
                    vertIdx = this->triangleColors[j] & 0xFFFF;
                    cosAngle = (vertIdx >> 10) & 0x3F;
                    temp = (vertIdx >> 7) & 0x7;
                    lookupIdx = vertIdx & 0x7F;
                    jint newHue = (cosAngle + transformX) & 0x3F;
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
                    this->triangleColors[j] = (jshort)((newHue << 10) | (temp << 7) | lookupIdx);
                }
                if (verts.length() > 0) {
                    this->colorBuffer->valid = false;
                }
            }
        }
    }
}

// client!td.a (IIII)V
void GlModel::transformShadowBone(jint transformType, jint transformX, jint transformY, jint transformZ) {
    jint i = 0;
    jint sinAngle = 0;
    if (transformType == 0) {
        i = 0;
        GlModel::originX = 0;
        GlModel::originY = 0;
        GlModel::originZ = 0;
        for (sinAngle = 0; sinAngle < this->vertexCount; sinAngle++) {
            GlModel::originX += this->vertexX[sinAngle];
            GlModel::originY += this->vertexY[sinAngle];
            GlModel::originZ += this->vertexZ[sinAngle];
            i++;
        }
        if (i > 0) {
            GlModel::originX = jvm::idiv(GlModel::originX, i) + transformX;
            GlModel::originY = jvm::idiv(GlModel::originY, i) + transformY;
            GlModel::originZ = jvm::idiv(GlModel::originZ, i) + transformZ;
        } else {
            GlModel::originX = transformX;
            GlModel::originY = transformY;
            GlModel::originZ = transformZ;
        }
    } else if (transformType == 1) {
        for (i = 0; i < this->vertexCount; i++) {
            this->vertexX[i] += transformX;
            this->vertexY[i] += transformY;
            this->vertexZ[i] += transformZ;
        }
    } else {
        jint cosAngle = 0;
        jint temp = 0;
        if (transformType == 2) {
            for (i = 0; i < this->vertexCount; i++) {
                this->vertexX[i] -= GlModel::originX;
                this->vertexY[i] -= GlModel::originY;
                this->vertexZ[i] -= GlModel::originZ;
                if (transformZ != 0) {
                    sinAngle = MathUtils::sin[transformZ];
                    cosAngle = MathUtils::cos[transformZ];
                    temp = (this->vertexY[i] * sinAngle + this->vertexX[i] * cosAngle + 32767) >> 16;
                    this->vertexY[i] = (this->vertexY[i] * cosAngle + 32767 - this->vertexX[i] * sinAngle) >> 16;
                    this->vertexX[i] = temp;
                }
                if (transformX != 0) {
                    sinAngle = MathUtils::sin[transformX];
                    cosAngle = MathUtils::cos[transformX];
                    temp = (this->vertexY[i] * cosAngle + 32767 - this->vertexZ[i] * sinAngle) >> 16;
                    this->vertexZ[i] = (this->vertexY[i] * sinAngle + this->vertexZ[i] * cosAngle + 32767) >> 16;
                    this->vertexY[i] = temp;
                }
                if (transformY != 0) {
                    sinAngle = MathUtils::sin[transformY];
                    cosAngle = MathUtils::cos[transformY];
                    temp = (this->vertexZ[i] * sinAngle + this->vertexX[i] * cosAngle + 32767) >> 16;
                    this->vertexZ[i] = (this->vertexZ[i] * cosAngle + 32767 - this->vertexX[i] * sinAngle) >> 16;
                    this->vertexX[i] = temp;
                }
                this->vertexX[i] += GlModel::originX;
                this->vertexY[i] += GlModel::originY;
                this->vertexZ[i] += GlModel::originZ;
            }
        } else if (transformType == 3) {
            for (i = 0; i < this->vertexCount; i++) {
                this->vertexX[i] -= GlModel::originX;
                this->vertexY[i] -= GlModel::originY;
                this->vertexZ[i] -= GlModel::originZ;
                this->vertexX[i] = this->vertexX[i] * transformX / 128;
                this->vertexY[i] = this->vertexY[i] * transformY / 128;
                this->vertexZ[i] = this->vertexZ[i] * transformZ / 128;
                this->vertexX[i] += GlModel::originX;
                this->vertexY[i] += GlModel::originY;
                this->vertexZ[i] += GlModel::originZ;
            }
        } else if (transformType == 5) {
            for (i = 0; i < this->triangleCount; i++) {
                sinAngle = (this->triangleAlpha[i] & 0xFF) + transformX * 8;
                if (sinAngle < 0) {
                    sinAngle = 0;
                } else if (sinAngle > 255) {
                    sinAngle = 255;
                }
                this->triangleAlpha[i] = (jbyte)sinAngle;
            }
            this->colorBuffer->valid = false;
        } else if (transformType == 7) {
            for (i = 0; i < this->triangleCount; i++) {
                sinAngle = this->triangleColors[i] & 0xFFFF;
                cosAngle = (sinAngle >> 10) & 0x3F;
                temp = (sinAngle >> 7) & 0x7;
                jint lightness = sinAngle & 0x7F;
                jint newHue = (cosAngle + transformX) & 0x3F;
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
                this->triangleColors[i] = (jshort)((newHue << 10) | (temp << 7) | lightness);
            }
            this->colorBuffer->valid = false;
        }
    }
}

// client!td.h ()I
jint GlModel::getMinX() {
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    return (jint)this->bounds->minX;
}

// client!td.w ()V
void GlModel::ensureBuffersAndDraw() {
    RT4_NOT_PORTED("GlModel.ensureBuffersAndDraw()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        if (this.triangleCount == 0) {
            return;
        }
        if (this.updateFlags != 0) {
            this.packInterleavedVertexData(true, !this.vertexBuffer.valid && (this.updateFlags & 0x1) != 0, !this.colorBuffer.valid && (this.updateFlags & 0x2) != 0, this.normalsBuffer != null && !this.normalsBuffer.valid && (this.updateFlags & 0x4) != 0, false);
        }
        this.packInterleavedVertexData(false, !this.vertexBuffer.valid, !this.colorBuffer.valid, this.normalsBuffer != null && !this.normalsBuffer.valid, !this.texCoordBuffer.valid);
        if (!this.indexBuffer.valid) {
            this.buildIndexBuffer();
        }
        if (this.deferredReleaseFlags != 0) {
            if ((this.deferredReleaseFlags & 0x1) != 0) {
                this.vertexX = null;
                this.vertexY = null;
                this.vertexZ = null;
                this.vertexLookup = null;
                this.vertexOffsets = null;
            }
            if ((this.deferredReleaseFlags & 0x2) != 0) {
                this.triangleColors = null;
                this.triangleAlpha = null;
            }
            if ((this.deferredReleaseFlags & 0x4) != 0) {
                this.normalX = null;
                this.normalY = null;
                this.normalZ = null;
                this.normalMagnitude = null;
            }
            if ((this.deferredReleaseFlags & 0x8) != 0) {
                this.vertexS = null;
                this.vertexT = null;
            }
            if ((this.deferredReleaseFlags & 0x10) != 0) {
                this.triangleVertexA = null;
                this.triangleVertexB = null;
                this.triangleVertexC = null;
            }
            this.deferredReleaseFlags = 0;
        }
        GlVertexBufferObject lastVbo = null;
        if (this.vertexBuffer.vbo != null) {
            this.vertexBuffer.vbo.bindArray();
            lastVbo = this.vertexBuffer.vbo;
            gl.glVertexPointer(3, GL2.GL_FLOAT, this.vertexBuffer.stride, this.vertexBuffer.pointer);
        }
        if (this.colorBuffer.vbo != null) {
            if (lastVbo != this.colorBuffer.vbo) {
                this.colorBuffer.vbo.bindArray();
                lastVbo = this.colorBuffer.vbo;
            }
            gl.glColorPointer(4, GL2.GL_UNSIGNED_BYTE, this.colorBuffer.stride, this.colorBuffer.pointer);
        }
        if (Preferences.highDetailLighting && this.normalsBuffer.vbo != null) {
            if (lastVbo != this.normalsBuffer.vbo) {
                this.normalsBuffer.vbo.bindArray();
                lastVbo = this.normalsBuffer.vbo;
            }
            gl.glNormalPointer(GL2.GL_FLOAT, this.normalsBuffer.stride, this.normalsBuffer.pointer);
        }
        if (this.texCoordBuffer.vbo != null) {
            if (lastVbo != this.texCoordBuffer.vbo) {
                this.texCoordBuffer.vbo.bindArray();
                lastVbo = this.texCoordBuffer.vbo;
            }
            gl.glTexCoordPointer(2, GL2.GL_FLOAT, this.texCoordBuffer.stride, this.texCoordBuffer.pointer);
        }
        if (this.indexBuffer.vbo != null) {
            this.indexBuffer.vbo.bindElementArray();
        }
        if (this.vertexBuffer.vbo == null || this.colorBuffer.vbo == null || Preferences.highDetailLighting && this.normalsBuffer.vbo == null || this.texCoordBuffer.vbo == null) {
            if (GlRenderer.arbVboSupported) {
                gl.glBindBuffer(GL2.GL_ARRAY_BUFFER, 0);
            }
            if (this.vertexBuffer.vbo == null) {
                this.vertexBuffer.buffer.position(this.vertexBuffer.pointer);
                gl.glVertexPointer(3, GL2.GL_FLOAT, this.vertexBuffer.stride, this.vertexBuffer.buffer);
            }
            if (this.colorBuffer.vbo == null) {
                this.colorBuffer.buffer.position(this.colorBuffer.pointer);
                gl.glColorPointer(4, GL2.GL_UNSIGNED_BYTE, this.colorBuffer.stride, this.colorBuffer.buffer);
            }
            if (Preferences.highDetailLighting && this.normalsBuffer.vbo == null) {
                this.normalsBuffer.buffer.position(this.normalsBuffer.pointer);
                gl.glNormalPointer(GL2.GL_FLOAT, this.normalsBuffer.stride, this.normalsBuffer.buffer);
            }
            if (this.texCoordBuffer.vbo == null) {
                this.texCoordBuffer.buffer.position(this.texCoordBuffer.pointer);
                gl.glTexCoordPointer(2, GL2.GL_FLOAT, this.texCoordBuffer.stride, this.texCoordBuffer.buffer);
            }
        }
        if (this.indexBuffer.vbo == null && GlRenderer.arbVboSupported) {
            gl.glBindBuffer(GL2.GL_ELEMENT_ARRAY_BUFFER, 0);
        }
        int groupCount = this.textureGroupOffsets.length - 1;
        for (int i = 0; i < groupCount; i++) {
            int startOffset = this.textureGroupOffsets[i];
            int endOffset = this.textureGroupOffsets[i + 1];
            short texture = this.triangleTextures[startOffset];
            if (texture == -1) {
                GlRenderer.setTextureId(-1);
                MaterialManager.setMaterial(0, 0);
            } else {
                Rasteriser.textureProvider.bindTexture(texture & 0xFFFF);
            }
            if (this.indexBuffer.vbo == null) {
                this.indexBuffer.buffer.position(startOffset * 12);
                gl.glDrawElements(GL2.GL_TRIANGLES, (endOffset - startOffset) * 3, GL2.GL_UNSIGNED_INT, this.indexBuffer.buffer);
            } else {
                gl.glDrawElements(GL2.GL_TRIANGLES, (endOffset - startOffset) * 3, GL2.GL_UNSIGNED_INT, startOffset * 12L);
            }
        }
    }
    */
}

// client!td.f ()V
void GlModel::resetAfterAnimation() {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] = (this->vertexX[i] + 7) >> 4;
        this->vertexY[i] = (this->vertexY[i] + 7) >> 4;
        this->vertexZ[i] = (this->vertexZ[i] + 7) >> 4;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.x ()V
void GlModel::mirrorZ() {
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        this->vertexZ[i] = -this->vertexZ[i];
    }
    if (this->normalZ != nullptr) {
        for (i = 0; i < this->uniqueVertexCount; i++) {
            this->normalZ[i] = (jshort)(-this->normalZ[i]);
        }
    }
    for (i = 0; i < this->triangleCount; i++) {
        jshort temp = this->triangleVertexA[i];
        this->triangleVertexA[i] = this->triangleVertexC[i];
        this->triangleVertexC[i] = temp;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
    if (this->normalsBuffer != nullptr) {
        this->normalsBuffer->valid = false;
    }
    this->indexBuffer->valid = false;
}

// client!td.d (I)V
void GlModel::rotateX(jint angle) {
    jint sinAngle = MathUtils::sin[angle];
    jint cosAngle = MathUtils::cos[angle];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint newY = (this->vertexY[i] * cosAngle - this->vertexZ[i] * sinAngle) >> 16;
        this->vertexZ[i] = (this->vertexY[i] * sinAngle + this->vertexZ[i] * cosAngle) >> 16;
        this->vertexY[i] = newY;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
}

// client!td.g (I)V
void GlModel::rotate45Degrees() {
    if (this->normalX == nullptr) {
        this->rotateY(256);
        return;
    }
    jint sinAngle = MathUtils::sin[256];
    jint cosAngle = MathUtils::cos[256];
    jint i = 0;
    jint newX = 0;
    for (i = 0; i < this->vertexCount; i++) {
        newX = (this->vertexZ[i] * sinAngle + this->vertexX[i] * cosAngle) >> 16;
        this->vertexZ[i] = (this->vertexZ[i] * cosAngle - this->vertexX[i] * sinAngle) >> 16;
        this->vertexX[i] = newX;
    }
    for (i = 0; i < this->uniqueVertexCount; i++) {
        newX = (this->normalZ[i] * sinAngle + this->normalX[i] * cosAngle) >> 16;
        this->normalZ[i] = (jshort)((this->normalZ[i] * cosAngle - this->normalX[i] * sinAngle) >> 16);
        this->normalX[i] = (jshort)newX;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
    if (this->normalsBuffer != nullptr) {
        this->normalsBuffer->valid = false;
    }
}

// client!td.a (Lclient!ek;)Lclient!ek;
jvm::Ref<SoftwareIndexedSprite> GlModel::projectShadow(jvm::Ref<SoftwareIndexedSprite> sprite) {
    if (this->uniqueVertexCount == 0) {
        return nullptr;
    }
    if (!this->bounds->valid) {
        this->calculateBounds();
    }
    jint minX = 0;
    jint maxX = 0;
    if (FogManager::lightX > 0) {
        minX = (this->bounds->minX - ((this->bounds->maxY * FogManager::lightX) >> 8)) >> 3;
        maxX = (this->bounds->maxX - ((this->bounds->minY * FogManager::lightX) >> 8)) >> 3;
    } else {
        minX = (this->bounds->minX - ((this->bounds->minY * FogManager::lightX) >> 8)) >> 3;
        maxX = (this->bounds->maxX - ((this->bounds->maxY * FogManager::lightX) >> 8)) >> 3;
    }
    jint minZ = 0;
    jint maxZ = 0;
    if (FogManager::lightZ > 0) {
        minZ = (this->bounds->minZ - ((this->bounds->maxY * FogManager::lightZ) >> 8)) >> 3;
        maxZ = (this->bounds->maxZ - ((this->bounds->minY * FogManager::lightZ) >> 8)) >> 3;
    } else {
        minZ = (this->bounds->minZ - ((this->bounds->minY * FogManager::lightZ) >> 8)) >> 3;
        maxZ = (this->bounds->maxZ - ((this->bounds->maxY * FogManager::lightZ) >> 8)) >> 3;
    }
    jint width = maxX + 1 - minX;
    jint height = maxZ + 1 - minZ;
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
    if (GlModel::pickVertexScreenX.length() < this->uniqueVertexCount) {
        GlModel::pickVertexScreenX = jvm::JArray<jint>(this->uniqueVertexCount);
        GlModel::pickVertexScreenY = jvm::JArray<jint>(this->uniqueVertexCount);
    }
    jint i = 0;
    jint endOff = 0;
    jint oi = 0;
    jint uniqueIdx = 0;
    for (i = 0; i < this->vertexCount; i++) {
        jint projX = ((this->vertexX[i] - ((this->vertexY[i] * FogManager::lightX) >> 8)) >> 3) - minX;
        jint projZ = ((this->vertexZ[i] - ((this->vertexY[i] * FogManager::lightZ) >> 8)) >> 3) - minZ;
        jint startOff = this->vertexOffsets[i];
        endOff = this->vertexOffsets[i + 1];
        for (oi = startOff; oi < endOff; oi++) {
            uniqueIdx = this->vertexLookup[oi] - 1;
            if (uniqueIdx == -1) {
                break;
            }
            GlModel::pickVertexScreenX[uniqueIdx] = projX;
            GlModel::pickVertexScreenY[uniqueIdx] = projZ;
        }
    }
    for (i = 0; i < this->triangleCount; i++) {
        if (this->triangleAlpha[i] <= 128) {
            jshort triA = this->triangleVertexA[i];
            jshort triB = this->triangleVertexB[i];
            jshort triC = this->triangleVertexC[i];
            endOff = GlModel::pickVertexScreenX[triA];
            oi = GlModel::pickVertexScreenX[triB];
            uniqueIdx = GlModel::pickVertexScreenX[triC];
            jint zA = GlModel::pickVertexScreenY[triA];
            jint zB = GlModel::pickVertexScreenY[triB];
            jint zC = GlModel::pickVertexScreenY[triC];
            if ((endOff - oi) * (zB - zC) - (zB - zA) * (uniqueIdx - oi) > 0) {
                Rasteriser::fillSpriteTriangle(shadow->pixels, zA, zB, zC, endOff, oi, uniqueIdx, width);
            }
        }
    }
    return shadow;
}

// client!td.l ()V
void GlModel::rotateClockwise() {
    for (jint i = 0; i < this->vertexCount; i++) {
        jint temp = this->vertexZ[i];
        this->vertexZ[i] = this->vertexX[i];
        this->vertexX[i] = -temp;
    }
    this->bounds->valid = false;
    this->vertexBuffer->valid = false;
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
    pickVertexScreenY = jvm::JArray<jint>(1);
    pickVertexScreenX = jvm::JArray<jint>(1);
}


} // namespace rt4
