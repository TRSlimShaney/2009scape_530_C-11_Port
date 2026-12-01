// rt4/RawModel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- RawModel --------------------------------------------------------------

jvm::JArray<jint> RawModel::SIN;
jvm::JArray<jint> RawModel::COS;
jvm::JArray<jint> RawModel::mergedVertexTagsA;
jvm::JArray<jint> RawModel::mergedVertexTagsB;
jint RawModel::mergeGeneration = 0;
jint RawModel::pickScreenY = 0;
jboolean RawModel::allowInput = false;

// client!gb.<init> ()V
RawModel::RawModel() {
}

// client!gb.<init> ([B)V
RawModel::RawModel(jvm::JArray<jbyte> src) {
    if (src[src.length() - 1] == -1 && src[src.length() - 2] == -1) {
        this->decodeNew(src);
    } else {
        this->decodeOld(src);
    }
}

// client!gb.<init> (III)V
RawModel::RawModel(jint vertexCount, jint triangleCount, jint texturedTriangleCount) {
    this->vertexX = jvm::JArray<jint>(vertexCount);
    this->vertexY = jvm::JArray<jint>(vertexCount);
    this->vertexZ = jvm::JArray<jint>(vertexCount);
    this->vertexBones = jvm::JArray<jint>(vertexCount);
    this->triangleVertexA = jvm::JArray<jint>(triangleCount);
    this->triangleVertexB = jvm::JArray<jint>(triangleCount);
    this->triangleVertexC = jvm::JArray<jint>(triangleCount);
    this->triangleInfo = jvm::JArray<jbyte>(triangleCount);
    this->trianglePriorities = jvm::JArray<jbyte>(triangleCount);
    this->triangleAlpha = jvm::JArray<jbyte>(triangleCount);
    this->triangleColors = jvm::JArray<jshort>(triangleCount);
    this->triangleTextures = jvm::JArray<jshort>(triangleCount);
    this->triangleTextureIndex = jvm::JArray<jbyte>(triangleCount);
    this->triangleBones = jvm::JArray<jint>(triangleCount);
}

// client!gb.<init> ([Lclient!gb;I)V
RawModel::RawModel(jvm::JArray<jvm::Ref<RawModel> > models, jint count) {
    jboolean keepInfo = false;
    jboolean keepPriorities = false;
    jboolean keepAlpha = false;
    jboolean keepBones = false;
    jboolean keepTextures = false;
    jboolean keepTextureIndex = false;
    this->vertexCount = 0;
    this->triangleCount = 0;
    this->texturedCount = 0;
    this->priority = (jbyte)-1;
    jint i = 0;
    for (i = 0; i < count; i++) {
        jvm::Ref<RawModel> model = models[i];
        if (model != nullptr) {
            this->vertexCount += model->vertexCount;
            this->triangleCount += model->triangleCount;
            this->texturedCount += model->texturedCount;
            if (model->trianglePriorities == nullptr) {
                if (this->priority == -1) {
                    this->priority = model->priority;
                }
                if (this->priority != model->priority) {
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
    this->vertexX = jvm::JArray<jint>(this->vertexCount);
    this->vertexY = jvm::JArray<jint>(this->vertexCount);
    this->vertexZ = jvm::JArray<jint>(this->vertexCount);
    this->vertexBones = jvm::JArray<jint>(this->vertexCount);
    this->vertexSources = jvm::JArray<jshort>(this->vertexCount);
    this->triangleVertexA = jvm::JArray<jint>(this->triangleCount);
    this->triangleVertexB = jvm::JArray<jint>(this->triangleCount);
    this->triangleVertexC = jvm::JArray<jint>(this->triangleCount);
    if (keepInfo) {
        this->triangleInfo = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (keepPriorities) {
        this->trianglePriorities = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (keepAlpha) {
        this->triangleAlpha = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (keepBones) {
        this->triangleBones = jvm::JArray<jint>(this->triangleCount);
    }
    if (keepTextures) {
        this->triangleTextures = jvm::JArray<jshort>(this->triangleCount);
    }
    if (keepTextureIndex) {
        this->triangleTextureIndex = jvm::JArray<jbyte>(this->triangleCount);
    }
    this->triangleColors = jvm::JArray<jshort>(this->triangleCount);
    this->triangleSources = jvm::JArray<jshort>(this->triangleCount);
    if (this->texturedCount > 0) {
        this->textureTypes = jvm::JArray<jbyte>(this->texturedCount);
        this->textureFacesP = jvm::JArray<jshort>(this->texturedCount);
        this->textureFacesM = jvm::JArray<jshort>(this->texturedCount);
        this->textureFacesN = jvm::JArray<jshort>(this->texturedCount);
        this->texturesScaleX = jvm::JArray<jshort>(this->texturedCount);
        this->texturesScaleY = jvm::JArray<jshort>(this->texturedCount);
        this->texturesScaleZ = jvm::JArray<jshort>(this->texturedCount);
        this->textureRotationY = jvm::JArray<jbyte>(this->texturedCount);
        this->textureDirection = jvm::JArray<jbyte>(this->texturedCount);
        this->textureSpeed = jvm::JArray<jbyte>(this->texturedCount);
        this->textureTransU = jvm::JArray<jbyte>(this->texturedCount);
        this->textureTransV = jvm::JArray<jbyte>(this->texturedCount);
    }
    this->vertexCount = 0;
    this->triangleCount = 0;
    this->texturedCount = 0;
    for (i = 0; i < count; i++) {
        jshort sourceBit = (jshort)(jvm::ishl(0x1, i));
        jvm::Ref<RawModel> other = models[i];
        if (other != nullptr) {
            jint t = 0;
            for (t = 0; t < other->triangleCount; t++) {
                if (keepInfo && other->triangleInfo != nullptr) {
                    this->triangleInfo[this->triangleCount] = other->triangleInfo[t];
                }
                if (keepPriorities) {
                    if (other->trianglePriorities == nullptr) {
                        this->trianglePriorities[this->triangleCount] = other->priority;
                    } else {
                        this->trianglePriorities[this->triangleCount] = other->trianglePriorities[t];
                    }
                }
                if (keepAlpha && other->triangleAlpha != nullptr) {
                    this->triangleAlpha[this->triangleCount] = other->triangleAlpha[t];
                }
                if (keepBones && other->triangleBones != nullptr) {
                    this->triangleBones[this->triangleCount] = other->triangleBones[t];
                }
                if (keepTextures) {
                    if (other->triangleTextures == nullptr) {
                        this->triangleTextures[this->triangleCount] = (jshort)-1;
                    } else {
                        this->triangleTextures[this->triangleCount] = other->triangleTextures[t];
                    }
                }
                if (keepTextureIndex) {
                    if ((other->triangleTextureIndex == nullptr) || (other->triangleTextureIndex[t] == -1)) {
                        this->triangleTextureIndex[this->triangleCount] = (jbyte)-1;
                    } else {
                        this->triangleTextureIndex[this->triangleCount] = (jbyte)(other->triangleTextureIndex[t] + this->texturedCount);
                    }
                }
                this->triangleColors[this->triangleCount] = other->triangleColors[t];
                this->triangleSources[this->triangleCount] = sourceBit;
                this->triangleVertexA[this->triangleCount] = this->addVertex(other, other->triangleVertexA[t], sourceBit);
                this->triangleVertexB[this->triangleCount] = this->addVertex(other, other->triangleVertexB[t], sourceBit);
                this->triangleVertexC[this->triangleCount] = this->addVertex(other, other->triangleVertexC[t], sourceBit);
                this->triangleCount++;
            }
            for (t = 0; t < other->texturedCount; t++) {
                jbyte type = this->textureTypes[this->texturedCount] = other->textureTypes[t];
                if (type == 0) {
                    this->textureFacesP[this->texturedCount] = (jshort)this->addVertex(other, (jint)other->textureFacesP[t], sourceBit);
                    this->textureFacesM[this->texturedCount] = (jshort)this->addVertex(other, (jint)other->textureFacesM[t], sourceBit);
                    this->textureFacesN[this->texturedCount] = (jshort)this->addVertex(other, (jint)other->textureFacesN[t], sourceBit);
                } else if (type >= 1 && type <= 3) {
                    this->textureFacesP[this->texturedCount] = other->textureFacesP[t];
                    this->textureFacesM[this->texturedCount] = other->textureFacesM[t];
                    this->textureFacesN[this->texturedCount] = other->textureFacesN[t];
                    this->texturesScaleX[this->texturedCount] = other->texturesScaleX[t];
                    this->texturesScaleY[this->texturedCount] = other->texturesScaleY[t];
                    this->texturesScaleZ[this->texturedCount] = other->texturesScaleZ[t];
                    this->textureRotationY[this->texturedCount] = other->textureRotationY[t];
                    this->textureDirection[this->texturedCount] = other->textureDirection[t];
                    this->textureSpeed[this->texturedCount] = other->textureSpeed[t];
                } else if (type == 2) {
                    this->textureTransU[this->texturedCount] = other->textureTransU[t];
                    this->textureTransV[this->texturedCount] = other->textureTransV[t];
                }
                this->texturedCount++;
            }
        }
    }
}

// client!gb.<init> (Lclient!gb;ZZZZ)V
RawModel::RawModel(jvm::Ref<RawModel> other, jboolean reuseVertices, jboolean reuseColors, jboolean reuseTextures, jboolean reuseNormals) {
    this->vertexCount = other->vertexCount;
    this->triangleCount = other->triangleCount;
    this->texturedCount = other->texturedCount;
    if (reuseVertices) {
        this->vertexX = other->vertexX;
        this->vertexY = other->vertexY;
        this->vertexZ = other->vertexZ;
    } else {
        this->vertexX = jvm::JArray<jint>(this->vertexCount);
        this->vertexY = jvm::JArray<jint>(this->vertexCount);
        this->vertexZ = jvm::JArray<jint>(this->vertexCount);
        jvm::arraycopy(other->vertexX, 0, this->vertexX, 0, this->vertexCount);
        jvm::arraycopy(other->vertexY, 0, this->vertexY, 0, this->vertexCount);
        jvm::arraycopy(other->vertexZ, 0, this->vertexZ, 0, this->vertexCount);
    }
    if (reuseColors) {
        this->triangleColors = other->triangleColors;
    } else {
        this->triangleColors = jvm::JArray<jshort>(this->triangleCount);
        jvm::arraycopy(other->triangleColors, 0, this->triangleColors, 0, this->triangleCount);
    }
    if (reuseTextures || (other->triangleTextures == nullptr)) {
        this->triangleTextures = other->triangleTextures;
    } else {
        this->triangleTextures = jvm::JArray<jshort>(this->triangleCount);
        jvm::arraycopy(other->triangleTextures, 0, this->triangleTextures, 0, this->triangleCount);
    }
    this->triangleAlpha = other->triangleAlpha;
    this->triangleVertexA = other->triangleVertexA;
    this->triangleVertexB = other->triangleVertexB;
    this->triangleVertexC = other->triangleVertexC;
    this->triangleInfo = other->triangleInfo;
    this->trianglePriorities = other->trianglePriorities;
    this->triangleTextureIndex = other->triangleTextureIndex;
    this->priority = other->priority;
    this->textureTypes = other->textureTypes;
    this->textureFacesP = other->textureFacesP;
    this->textureFacesM = other->textureFacesM;
    this->textureFacesN = other->textureFacesN;
    this->texturesScaleX = other->texturesScaleX;
    this->texturesScaleY = other->texturesScaleY;
    this->texturesScaleZ = other->texturesScaleZ;
    this->textureRotationY = other->textureRotationY;
    this->textureDirection = other->textureDirection;
    this->textureSpeed = other->textureSpeed;
    this->textureTransU = other->textureTransU;
    this->textureTransV = other->textureTransV;
    this->vertexBones = other->vertexBones;
    this->triangleBones = other->triangleBones;
    this->boneVertices = other->boneVertices;
    this->boneTriangles = other->boneTriangles;
    this->vertexNormals = other->vertexNormals;
    this->triangleNormals = other->triangleNormals;
    this->mergedNormals = other->mergedNormals;
    this->ambient = other->ambient;
    this->contrast = other->contrast;
}

RawModel::~RawModel() {
}

// client!gb.a ([[III)I
jint RawModel::interpolateHeight(jvm::JArray<jvm::JArray<jint> > heightmap, jint fineX, jint fineZ) {
    jint tileX = fineX >> 7;
    jint tileZ = fineZ >> 7;
    if ((tileX < 0) || (tileZ < 0) || (tileX >= heightmap.length()) || (tileZ >= heightmap[0].length())) {
        return 0;
    }
    jint fracX = fineX & 0x7F;
    jint fracZ = fineZ & 0x7F;
    jint topInterp = (heightmap[tileX][tileZ] * (128 - fracX) + heightmap[tileX + 1][tileZ] * fracX) >> 7;
    jint bottomInterp = (heightmap[tileX][tileZ + 1] * (128 - fracX) + heightmap[tileX + 1][tileZ + 1] * fracX) >> 7;
    return (topInterp * (128 - fracZ) + bottomInterp * fracZ) >> 7;
}

// client!gb.a (Lclient!ve;II)Lclient!gb;
jvm::Ref<RawModel> RawModel::create(jvm::Ref<Js5> archive, jint id) {
    jvm::JArray<jbyte> data = archive->fetchFile(id, 0);
    return data == nullptr ? jvm::Ref<RawModel>() : jvm::jnew<RawModel>(data);
}

// client!gb.c ()V
void RawModel::negateXz() {
    for (jint v = 0; v < this->vertexCount; v++) {
        this->vertexX[v] = -this->vertexX[v];
        this->vertexZ[v] = -this->vertexZ[v];
    }
    this->invalidate();
}

// client!gb.e ()V
void RawModel::swapXz() {
    for (jint v = 0; v < this->vertexCount; v++) {
        jint temp = this->vertexX[v];
        this->vertexX[v] = this->vertexZ[v];
        this->vertexZ[v] = -temp;
    }
    this->invalidate();
}

// client!gb.b (I)V
void RawModel::rotate(jint theta) {
    jint sin = RawModel::SIN[theta];
    jint cos = RawModel::COS[theta];
    for (jint v = 0; v < this->vertexCount; v++) {
        jint temp = (this->vertexY[v] * sin + this->vertexX[v] * cos) >> 16;
        this->vertexY[v] = (this->vertexY[v] * cos - this->vertexX[v] * sin) >> 16;
        this->vertexX[v] = temp;
    }
    this->invalidate();
}

// client!gb.f ()V
void RawModel::calculateBounds() {
    if (this->boundsValid) {
        return;
    }
    this->boundsValid = true;
    jint minX = 32767;
    jint minY = 32767;
    jint minZ = 32767;
    jint maxX = -32768;
    jint maxY = -32768;
    jint maxZ = -32768;
    for (jint v = 0; v < this->vertexCount; v++) {
        jint x = this->vertexX[v];
        jint y = this->vertexY[v];
        jint z = this->vertexZ[v];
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
    this->minX = (jshort)minX;
    this->maxX = (jshort)maxX;
    this->minY = (jshort)minY;
    this->maxY = (jshort)maxY;
    this->minZ = (jshort)minZ;
    this->maxZ = (jshort)maxZ;
}

// client!gb.b (III)V
void RawModel::resize(jint x, jint y, jint z) {
    for (jint v = 0; v < this->vertexCount; v++) {
        this->vertexX[v] = this->vertexX[v] * x / 128;
        this->vertexY[v] = this->vertexY[v] * y / 128;
        this->vertexZ[v] = this->vertexZ[v] * z / 128;
    }
    this->invalidate();
}

// client!gb.a (III)Lclient!th;
jvm::Ref<Entity> RawModel::createModel() {
    return this->createModel((jint)this->ambient, (jint)this->contrast, -50, -10, -50);
}

// client!gb.a (Lclient!gb;IS)I
jint RawModel::addVertex(jvm::Ref<RawModel> m, jint vertex, jshort source) {
    jint x = m->vertexX[vertex];
    jint y = m->vertexY[vertex];
    jint z = m->vertexZ[vertex];
    for (jint i = 0; i < this->vertexCount; i++) {
        if (x == this->vertexX[i] && y == this->vertexY[i] && z == this->vertexZ[i]) {
            this->vertexSources[i] |= source;
            return i;
        }
    }
    this->vertexX[this->vertexCount] = x;
    this->vertexY[this->vertexCount] = y;
    this->vertexZ[this->vertexCount] = z;
    this->vertexSources[this->vertexCount] = source;
    if (m->vertexBones != nullptr) {
        this->vertexBones[this->vertexCount] = m->vertexBones[vertex];
    }
    return this->vertexCount++;
}

// client!gb.a ([[IIIIII)V
void RawModel::alignToTerrain(jvm::JArray<jvm::JArray<jint> > heightmap, jint centerX, jint baseHeight, jint centerZ, jint sizeX, jint sizeZ) {
    jint negHalfX = -sizeX / 2;
    jint negHalfZ = -sizeZ / 2;
    jint heightSW = RawModel::interpolateHeight(heightmap, centerX + negHalfX, centerZ + negHalfZ);
    jint halfX = sizeX / 2;
    jint negHalfZ2 = -sizeZ / 2;
    jint heightSE = RawModel::interpolateHeight(heightmap, centerX + halfX, centerZ + negHalfZ2);
    jint negHalfX2 = -sizeX / 2;
    jint halfZ = sizeZ / 2;
    jint heightNW = RawModel::interpolateHeight(heightmap, centerX + negHalfX2, centerZ + halfZ);
    jint halfX2 = sizeX / 2;
    jint halfZ2 = sizeZ / 2;
    jint heightNE = RawModel::interpolateHeight(heightmap, centerX + halfX2, centerZ + halfZ2);
    jint minSouth = heightSW < heightSE ? heightSW : heightSE;
    jint minNorth = heightNW < heightNE ? heightNW : heightNE;
    jint minEast = heightSE < heightNE ? heightSE : heightNE;
    jint minWest = heightSW < heightNW ? heightSW : heightNW;
    if (sizeZ != 0) {
        jint rollAngle = jvm::d2i((std::atan2((jdouble)(minSouth - minNorth), (jdouble)sizeZ) * 325.95)) & 0x7FF;
        if (rollAngle != 0) {
            this->rotateX(rollAngle);
        }
    }
    if (sizeX != 0) {
        jint pitchAngle = jvm::d2i((std::atan2((jdouble)(minWest - minEast), (jdouble)sizeX) * 325.95)) & 0x7FF;
        if (pitchAngle != 0) {
            this->rotate(pitchAngle);
        }
    }
    jint avgHeight = heightSW + heightNE;
    if (heightSE + heightNW < avgHeight) {
        avgHeight = heightSE + heightNW;
    }
    avgHeight = (avgHeight >> 1) - baseHeight;
    if (avgHeight != 0) {
        this->translate(0, avgHeight, 0);
    }
}

// client!gb.a (IIIIIIIIJILclient!ga;)V
void RawModel::render(jint yaw, jint sinPitch, jint cosPitch, jint sinYaw, jint cosYaw, jint offsetX, jint offsetY, jint offsetZ, jlong key, jint bitset, jvm::Ref<ParticleSystem> particleSystem) {
}

// client!gb.g ()V
void RawModel::calculateNormals() {
    if (this->vertexNormals != nullptr) {
        return;
    }
    this->vertexNormals = jvm::JArray<jvm::Ref<VertexNormal> >(this->vertexCount);
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        this->vertexNormals[i] = jvm::jnew<VertexNormal>();
    }
    for (i = 0; i < this->triangleCount; i++) {
        jint vA = this->triangleVertexA[i];
        jint vB = this->triangleVertexB[i];
        jint vC = this->triangleVertexC[i];
        jint dxAB = this->vertexX[vB] - this->vertexX[vA];
        jint dyAB = this->vertexY[vB] - this->vertexY[vA];
        jint dzAB = this->vertexZ[vB] - this->vertexZ[vA];
        jint dxAC = this->vertexX[vC] - this->vertexX[vA];
        jint dyAC = this->vertexY[vC] - this->vertexY[vA];
        jint dzAC = this->vertexZ[vC] - this->vertexZ[vA];
        jint nx = dyAB * dzAC - dyAC * dzAB;
        jint ny = dzAB * dxAC - dzAC * dxAB;
        jint nz = 0;
        for (nz = dxAB * dyAC - dxAC * dyAB; (nx > 8192) || (ny > 8192) || (nz > 8192) || (nx < -8192) || (ny < -8192) || (nz < -8192); nz >>= 1) {
            nx >>= 1;
            ny >>= 1;
        }
        jint length = jvm::d2i(std::sqrt((jdouble)(nx * nx + ny * ny + nz * nz)));
        if (length <= 0) {
            length = 1;
        }
        nx = jvm::idiv(nx * 256, length);
        ny = jvm::idiv(ny * 256, length);
        nz = jvm::idiv(nz * 256, length);
        jbyte info = 0;
        if (this->triangleInfo == nullptr) {
            info = (jbyte)0;
        } else {
            info = this->triangleInfo[i];
        }
        if (info == 0) {
            jvm::Ref<VertexNormal> n1 = this->vertexNormals[vA];
            n1->x += nx;
            n1->y += ny;
            n1->z += nz;
            n1->magnitude++;
            jvm::Ref<VertexNormal> n2 = this->vertexNormals[vB];
            n2->x += nx;
            n2->y += ny;
            n2->z += nz;
            n2->magnitude++;
            jvm::Ref<VertexNormal> n3 = this->vertexNormals[vC];
            n3->x += nx;
            n3->y += ny;
            n3->z += nz;
            n3->magnitude++;
        } else if (info == 1) {
            if (this->triangleNormals == nullptr) {
                this->triangleNormals = jvm::JArray<jvm::Ref<TriangleNormal> >(this->triangleCount);
            }
            jvm::Ref<TriangleNormal> n = this->triangleNormals[i] = jvm::jnew<TriangleNormal>();
            n->x = nx;
            n->y = ny;
            n->z = nz;
        }
    }
}

// client!gb.a (SS)V
void RawModel::retexture(jshort src, jshort dest) {
    if (this->triangleTextures == nullptr) {
        return;
    }
    for (jint i = 0; i < this->triangleCount; i++) {
        if (this->triangleTextures[i] == src) {
            this->triangleTextures[i] = dest;
        }
    }
}

// client!gb.a (II[[I[[IIIIZZ)Lclient!gb;
jvm::Ref<RawModel> RawModel::placeOnTerrain(jint orientation, jint sizeParam, jvm::JArray<jvm::JArray<jint> > heightmap, jvm::JArray<jvm::JArray<jint> > heightmap2, jint fineX, jint baseHeight, jint fineZ) {
    this->calculateBounds();
    jint westEdge = fineX + this->minX;
    jint eastEdge = fineX + this->maxX;
    jint southEdge = fineZ + this->minZ;
    jint northEdge = fineZ + this->maxZ;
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
    m->vertexCount = this->vertexCount;
    m->triangleCount = this->triangleCount;
    m->texturedCount = this->texturedCount;
    m->triangleVertexA = this->triangleVertexA;
    m->triangleVertexB = this->triangleVertexB;
    m->triangleVertexC = this->triangleVertexC;
    m->triangleInfo = this->triangleInfo;
    m->trianglePriorities = this->trianglePriorities;
    m->triangleAlpha = this->triangleAlpha;
    m->triangleTextureIndex = this->triangleTextureIndex;
    m->triangleColors = this->triangleColors;
    m->triangleTextures = this->triangleTextures;
    m->priority = this->priority;
    m->textureTypes = this->textureTypes;
    m->textureFacesP = this->textureFacesP;
    m->textureFacesM = this->textureFacesM;
    m->textureFacesN = this->textureFacesN;
    m->texturesScaleX = this->texturesScaleX;
    m->texturesScaleY = this->texturesScaleY;
    m->texturesScaleZ = this->texturesScaleZ;
    m->textureRotationY = this->textureRotationY;
    m->textureDirection = this->textureDirection;
    m->textureSpeed = this->textureSpeed;
    m->textureTransU = this->textureTransU;
    m->textureTransV = this->textureTransV;
    m->vertexBones = this->vertexBones;
    m->triangleBones = this->triangleBones;
    m->boneVertices = this->boneVertices;
    m->boneTriangles = this->boneTriangles;
    m->ambient = this->ambient;
    m->contrast = this->contrast;
    m->vertexNormals = this->vertexNormals;
    m->triangleNormals = this->triangleNormals;
    m->mergedNormals = this->mergedNormals;
    if (orientation == 3) {
        m->vertexX = ArrayUtils::copyOfNullable(this->vertexX);
        m->vertexY = ArrayUtils::copyOfNullable(this->vertexY);
        m->vertexZ = ArrayUtils::copyOfNullable(this->vertexZ);
    } else {
        m->vertexX = this->vertexX;
        m->vertexY = jvm::JArray<jint>(m->vertexCount);
        m->vertexZ = this->vertexZ;
    }
    jint v = 0;
    jint vx = 0;
    jint vz = 0;
    jint fracX = 0;
    jint fracZ = 0;
    jint tileX = 0;
    jint tileZ = 0;
    jint topInterp = 0;
    jint bottomInterp = 0;
    jint interpHeight = 0;
    if (orientation == 1) {
        for (v = 0; v < m->vertexCount; v++) {
            vx = this->vertexX[v] + fineX;
            vz = this->vertexZ[v] + fineZ;
            fracX = vx & 0x7F;
            fracZ = vz & 0x7F;
            tileX = vx >> 7;
            tileZ = vz >> 7;
            topInterp = (heightmap[tileX][tileZ] * (128 - fracX) + heightmap[tileX + 1][tileZ] * fracX) >> 7;
            bottomInterp = (heightmap[tileX][tileZ + 1] * (128 - fracX) + heightmap[tileX + 1][tileZ + 1] * fracX) >> 7;
            interpHeight = (topInterp * (128 - fracZ) + bottomInterp * fracZ) >> 7;
            m->vertexY[v] = this->vertexY[v] + interpHeight - baseHeight;
        }
    } else {
        jint finalHeight = 0;
        if (orientation == 2) {
            for (v = 0; v < m->vertexCount; v++) {
                vx = jvm::idiv((this->vertexY[v] << 16), this->minY);
                if (vx < sizeParam) {
                    vz = this->vertexX[v] + fineX;
                    fracX = this->vertexZ[v] + fineZ;
                    fracZ = vz & 0x7F;
                    tileX = fracX & 0x7F;
                    tileZ = vz >> 7;
                    topInterp = fracX >> 7;
                    bottomInterp = (heightmap[tileZ][topInterp] * (128 - fracZ) + heightmap[tileZ + 1][topInterp] * fracZ) >> 7;
                    interpHeight = (heightmap[tileZ][topInterp + 1] * (128 - fracZ) + heightmap[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                    finalHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                    m->vertexY[v] = this->vertexY[v] + jvm::idiv((finalHeight - baseHeight) * (sizeParam - vx), sizeParam);
                } else {
                    m->vertexY[v] = this->vertexY[v];
                }
            }
        } else if (orientation == 3) {
            v = (sizeParam & 0xFF) * 4;
            vx = ((sizeParam >> 8) & 0xFF) * 4;
            this->alignToTerrain(heightmap, fineX, baseHeight, fineZ, v, vx);
        } else if (orientation == 4) {
            v = this->maxY - this->minY;
            for (vx = 0; vx < this->vertexCount; vx++) {
                vz = this->vertexX[vx] + fineX;
                fracX = this->vertexZ[vx] + fineZ;
                fracZ = vz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = vz >> 7;
                topInterp = fracX >> 7;
                bottomInterp = (heightmap2[tileZ][topInterp] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp] * fracZ) >> 7;
                interpHeight = (heightmap2[tileZ][topInterp + 1] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                finalHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                m->vertexY[vx] = this->vertexY[vx] + finalHeight + v - baseHeight;
            }
        } else if (orientation == 5) {
            v = this->maxY - this->minY;
            for (vx = 0; vx < this->vertexCount; vx++) {
                vz = this->vertexX[vx] + fineX;
                fracX = this->vertexZ[vx] + fineZ;
                fracZ = vz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = vz >> 7;
                topInterp = fracX >> 7;
                bottomInterp = (heightmap[tileZ][topInterp] * (128 - fracZ) + heightmap[tileZ + 1][topInterp] * fracZ) >> 7;
                interpHeight = (heightmap[tileZ][topInterp + 1] * (128 - fracZ) + heightmap[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                finalHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                bottomInterp = (heightmap2[tileZ][topInterp] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp] * fracZ) >> 7;
                interpHeight = (heightmap2[tileZ][topInterp + 1] * (128 - fracZ) + heightmap2[tileZ + 1][topInterp + 1] * fracZ) >> 7;
                jint bridgeHeight = (bottomInterp * (128 - tileX) + interpHeight * tileX) >> 7;
                jint heightDiff = finalHeight - bridgeHeight;
                m->vertexY[vx] = ((jvm::idiv((this->vertexY[vx] << 8), v) * heightDiff) >> 8) - (baseHeight - finalHeight);
            }
        }
    }
    this->boundsValid = false;
    return m;
}

// client!gb.b (IIIII)Lclient!w;
jvm::Ref<SoftwareModel> RawModel::createSoftwareModel(jint ambient, jint contrast) {
    return jvm::jnew<SoftwareModel>(jvm::Ref<RawModel>(this), ambient, contrast, -50, -10, -50);
}

// client!gb.a (IIIII)V
void RawModel::updateModel(jint yaw, jint x, jint y, jint z, jint bitset) {
}

// client!gb.c (III)V
void RawModel::translate(jint x, jint y, jint z) {
    for (jint v = 0; v < this->vertexCount; v++) {
        this->vertexX[v] += x;
        this->vertexY[v] += y;
        this->vertexZ[v] += z;
    }
    this->invalidate();
}

// client!gb.h ()V
void RawModel::negateZAndReverseFaces() {
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        this->vertexZ[i] = -this->vertexZ[i];
    }
    for (i = 0; i < this->triangleCount; i++) {
        jint temp = this->triangleVertexA[i];
        this->triangleVertexA[i] = this->triangleVertexC[i];
        this->triangleVertexC[i] = temp;
    }
    this->invalidate();
}

// client!gb.a ()Z
jboolean RawModel::canMerge() {
    return true;
}

// client!gb.a ([B)V
void RawModel::decodeNew(jvm::JArray<jbyte> src) {
    jvm::Ref<Buffer> buffer1 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer2 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer3 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer4 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer5 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer6 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer7 = jvm::jnew<Buffer>(src);
    buffer1->offset = src.length() - 23;
    jint vertexCount = buffer1->g2();
    jint triangleCount = buffer1->g2();
    jint texturedCount = buffer1->g1();
    jint hasInfo = buffer1->g1();
    jboolean hasTriangleInfo = (hasInfo & 0x1) == 1;
    jboolean hasParticleEmitters = (hasInfo & 0x2) == 2;
    jint priority = buffer1->g1();
    jint hasAlpha = buffer1->g1();
    jint hasTriangleBones = buffer1->g1();
    jint hasTextures = buffer1->g1();
    jint hasVertexBones = buffer1->g1();
    jint dxDataLength = buffer1->g2();
    jint dyDataLength = buffer1->g2();
    jint dzDataLength = buffer1->g2();
    jint vertexIndexDataLength = buffer1->g2();
    jint triangleTextureDataLength = buffer1->g2();
    jint simpleTextureFaceCount = 0;
    jint complexTextureFaceCount = 0;
    jint cubeTextureFaceCount = 0;
    if (texturedCount > 0) {
        this->textureTypes = jvm::JArray<jbyte>(texturedCount);
        buffer1->offset = 0;
        for (jint i = 0; i < texturedCount; i++) {
            jbyte type = this->textureTypes[i] = buffer1->g1b();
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
    jint offset = texturedCount + vertexCount;
    jint triangleInfoDataOffset = offset;
    if (hasTriangleInfo) {
        offset += triangleCount;
    }
    jint triangleTypeDataOffset = offset;
    offset += triangleCount;
    jint trianglePriorityDataOffset = offset;
    if (priority == 255) {
        offset += triangleCount;
    }
    jint triangleBonesDataOffset = offset;
    if (hasTriangleBones == 1) {
        offset += triangleCount;
    }
    jint vertexBonesDataOffset = offset;
    if (hasVertexBones == 1) {
        offset += vertexCount;
    }
    jint triangleAlphaDataOffset = offset;
    if (hasAlpha == 1) {
        offset += triangleCount;
    }
    jint vertexIndexDataOffset = offset;
    offset += vertexIndexDataLength;
    jint triangleTexturesDataOffset = offset;
    if (hasTextures == 1) {
        offset += triangleCount * 2;
    }
    jint triangleTextureIndexDataOffset = offset;
    offset += triangleTextureDataLength;
    jint triangleColorDataOffset = offset;
    offset += triangleCount * 2;
    jint dxDataOffset = offset;
    offset += dxDataLength;
    jint dyDataOffset = offset;
    offset += dyDataLength;
    jint dzDataOffset = offset;
    offset += dzDataLength;
    jint simplePmnDataOffset = offset;
    offset += simpleTextureFaceCount * 6;
    jint complexPmnDataOffset = offset;
    offset += complexTextureFaceCount * 6;
    jint complexScaleDataOffset = offset;
    offset += complexTextureFaceCount * 6;
    jint complexRotationDataOffset = offset;
    offset += complexTextureFaceCount;
    jint cube1DataOffset = offset;
    offset += complexTextureFaceCount;
    jint cube2DataOffset = offset;
    offset += complexTextureFaceCount + cubeTextureFaceCount * 2;
    this->vertexCount = vertexCount;
    this->triangleCount = triangleCount;
    this->texturedCount = texturedCount;
    this->vertexX = jvm::JArray<jint>(vertexCount);
    this->vertexY = jvm::JArray<jint>(vertexCount);
    this->vertexZ = jvm::JArray<jint>(vertexCount);
    this->triangleVertexA = jvm::JArray<jint>(triangleCount);
    this->triangleVertexB = jvm::JArray<jint>(triangleCount);
    this->triangleVertexC = jvm::JArray<jint>(triangleCount);
    if (hasVertexBones == 1) {
        this->vertexBones = jvm::JArray<jint>(vertexCount);
    }
    if (hasTriangleInfo) {
        this->triangleInfo = jvm::JArray<jbyte>(triangleCount);
    }
    if (priority == 255) {
        this->trianglePriorities = jvm::JArray<jbyte>(triangleCount);
    } else {
        this->priority = (jbyte)priority;
    }
    if (hasAlpha == 1) {
        this->triangleAlpha = jvm::JArray<jbyte>(triangleCount);
    }
    if (hasTriangleBones == 1) {
        this->triangleBones = jvm::JArray<jint>(triangleCount);
    }
    if (hasTextures == 1) {
        this->triangleTextures = jvm::JArray<jshort>(triangleCount);
    }
    if (hasTextures == 1 && texturedCount > 0) {
        this->triangleTextureIndex = jvm::JArray<jbyte>(triangleCount);
    }
    this->triangleColors = jvm::JArray<jshort>(triangleCount);
    if (texturedCount > 0) {
        this->textureFacesP = jvm::JArray<jshort>(texturedCount);
        this->textureFacesM = jvm::JArray<jshort>(texturedCount);
        this->textureFacesN = jvm::JArray<jshort>(texturedCount);
        if (complexTextureFaceCount > 0) {
            this->texturesScaleX = jvm::JArray<jshort>(complexTextureFaceCount);
            this->texturesScaleY = jvm::JArray<jshort>(complexTextureFaceCount);
            this->texturesScaleZ = jvm::JArray<jshort>(complexTextureFaceCount);
            this->textureRotationY = jvm::JArray<jbyte>(complexTextureFaceCount);
            this->textureDirection = jvm::JArray<jbyte>(complexTextureFaceCount);
            this->textureSpeed = jvm::JArray<jbyte>(complexTextureFaceCount);
        }
        if (cubeTextureFaceCount > 0) {
            this->textureTransU = jvm::JArray<jbyte>(cubeTextureFaceCount);
            this->textureTransV = jvm::JArray<jbyte>(cubeTextureFaceCount);
        }
    }
    buffer1->offset = texturedCount;
    buffer2->offset = dxDataOffset;
    buffer3->offset = dyDataOffset;
    buffer4->offset = dzDataOffset;
    buffer5->offset = vertexBonesDataOffset;
    jint prevVertexX = 0;
    jint prevVertexY = 0;
    jint prevVertexZ = 0;
    for (jint v = 0; v < vertexCount; v++) {
        jint flags = buffer1->g1();
        jint dx = 0;
        if ((flags & 0x1) != 0) {
            dx = buffer2->gsmart();
        }
        jint dy = 0;
        if ((flags & 0x2) != 0) {
            dy = buffer3->gsmart();
        }
        jint dz = 0;
        if ((flags & 0x4) != 0) {
            dz = buffer4->gsmart();
        }
        this->vertexX[v] = prevVertexX + dx;
        this->vertexY[v] = prevVertexY + dy;
        this->vertexZ[v] = prevVertexZ + dz;
        prevVertexX = this->vertexX[v];
        prevVertexY = this->vertexY[v];
        prevVertexZ = this->vertexZ[v];
        if (hasVertexBones == 1) {
            this->vertexBones[v] = buffer5->g1();
        }
    }
    buffer1->offset = triangleColorDataOffset;
    buffer2->offset = triangleInfoDataOffset;
    buffer3->offset = trianglePriorityDataOffset;
    buffer4->offset = triangleAlphaDataOffset;
    buffer5->offset = triangleBonesDataOffset;
    buffer6->offset = triangleTexturesDataOffset;
    buffer7->offset = triangleTextureIndexDataOffset;
    for (jint t = 0; t < triangleCount; t++) {
        this->triangleColors[t] = (jshort)buffer1->g2();
        if (hasTriangleInfo) {
            this->triangleInfo[t] = buffer2->g1b();
        }
        if (priority == 255) {
            this->trianglePriorities[t] = buffer3->g1b();
        }
        if (hasAlpha == 1) {
            this->triangleAlpha[t] = buffer4->g1b();
        }
        if (hasTriangleBones == 1) {
            this->triangleBones[t] = buffer5->g1();
        }
        if (hasTextures == 1) {
            this->triangleTextures[t] = (jshort)(buffer6->g2() - 1);
        }
        if (this->triangleTextureIndex != nullptr) {
            if (this->triangleTextures[t] == -1) {
                this->triangleTextureIndex[t] = (jbyte)-1;
            } else {
                this->triangleTextureIndex[t] = (jbyte)(buffer7->g1() - 1);
            }
        }
    }
    buffer1->offset = vertexIndexDataOffset;
    buffer2->offset = triangleTypeDataOffset;
    jint a = 0;
    jint b = 0;
    jint c = 0;
    jint last = 0;
    for (jint t = 0; t < triangleCount; t++) {
        jint type = buffer2->g1();
        if (type == 1) {
            a = buffer1->gsmart() + last;
            b = buffer1->gsmart() + a;
            c = buffer1->gsmart() + b;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b;
            this->triangleVertexC[t] = c;
        } else if (type == 2) {
            b = c;
            c = buffer1->gsmart() + last;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b;
            this->triangleVertexC[t] = c;
        } else if (type == 3) {
            a = c;
            c = buffer1->gsmart() + last;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b;
            this->triangleVertexC[t] = c;
        } else if (type == 4) {
            jint b0 = a;
            a = b;
            b = b0;
            c = buffer1->gsmart() + last;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b0;
            this->triangleVertexC[t] = c;
        }
    }
    buffer1->offset = simplePmnDataOffset;
    buffer2->offset = complexPmnDataOffset;
    buffer3->offset = complexScaleDataOffset;
    buffer4->offset = complexRotationDataOffset;
    buffer5->offset = cube1DataOffset;
    buffer6->offset = cube2DataOffset;
    for (jint t = 0; t < texturedCount; t++) {
        jint type = this->textureTypes[t] & 0xFF;
        if (type == 0) {
            this->textureFacesP[t] = (jshort)buffer1->g2();
            this->textureFacesM[t] = (jshort)buffer1->g2();
            this->textureFacesN[t] = (jshort)buffer1->g2();
        } else if (type == 1) {
            this->textureFacesP[t] = (jshort)buffer2->g2();
            this->textureFacesM[t] = (jshort)buffer2->g2();
            this->textureFacesN[t] = (jshort)buffer2->g2();
            this->texturesScaleX[t] = (jshort)buffer3->g2();
            this->texturesScaleY[t] = (jshort)buffer3->g2();
            this->texturesScaleZ[t] = (jshort)buffer3->g2();
            this->textureRotationY[t] = buffer4->g1b();
            this->textureDirection[t] = buffer5->g1b();
            this->textureSpeed[t] = buffer6->g1b();
        } else if (type == 2) {
            this->textureFacesP[t] = (jshort)buffer2->g2();
            this->textureFacesM[t] = (jshort)buffer2->g2();
            this->textureFacesN[t] = (jshort)buffer2->g2();
            this->texturesScaleX[t] = (jshort)buffer3->g2();
            this->texturesScaleY[t] = (jshort)buffer3->g2();
            this->texturesScaleZ[t] = (jshort)buffer3->g2();
            this->textureRotationY[t] = buffer4->g1b();
            this->textureDirection[t] = buffer5->g1b();
            this->textureSpeed[t] = buffer6->g1b();
            this->textureTransU[t] = buffer6->g1b();
            this->textureTransV[t] = buffer6->g1b();
        } else if (type == 3) {
            this->textureFacesP[t] = (jshort)buffer2->g2();
            this->textureFacesM[t] = (jshort)buffer2->g2();
            this->textureFacesN[t] = (jshort)buffer2->g2();
            this->texturesScaleX[t] = (jshort)buffer3->g2();
            this->texturesScaleY[t] = (jshort)buffer3->g2();
            this->texturesScaleZ[t] = (jshort)buffer3->g2();
            this->textureRotationY[t] = buffer4->g1b();
            this->textureDirection[t] = buffer5->g1b();
            this->textureSpeed[t] = buffer6->g1b();
        }
    }
    if (hasParticleEmitters) {
        buffer1->offset = offset;
        jint particleEmittersLen = buffer1->g1();
        if (particleEmittersLen > 0) {
            buffer1->offset += particleEmittersLen * 4;
        }
        jint particleEffectorsLen = buffer1->g1();
        if (particleEffectorsLen > 0) {
            buffer1->offset += particleEffectorsLen * 4;
        }
    }
}

// client!gb.i ()Lclient!gb;
jvm::Ref<RawModel> RawModel::shallowCopy() {
    jvm::Ref<RawModel> m = jvm::jnew<RawModel>();
    if (this->triangleInfo != nullptr) {
        m->triangleInfo = jvm::JArray<jbyte>(this->triangleCount);
        jvm::arraycopy(this->triangleInfo, 0, m->triangleInfo, 0, this->triangleCount);
    }
    m->vertexCount = this->vertexCount;
    m->triangleCount = this->triangleCount;
    m->texturedCount = this->texturedCount;
    m->vertexX = this->vertexX;
    m->vertexY = this->vertexY;
    m->vertexZ = this->vertexZ;
    m->triangleVertexA = this->triangleVertexA;
    m->triangleVertexB = this->triangleVertexB;
    m->triangleVertexC = this->triangleVertexC;
    m->trianglePriorities = this->trianglePriorities;
    m->triangleAlpha = this->triangleAlpha;
    m->triangleTextureIndex = this->triangleTextureIndex;
    m->triangleColors = this->triangleColors;
    m->triangleTextures = this->triangleTextures;
    m->priority = this->priority;
    m->textureTypes = this->textureTypes;
    m->textureFacesP = this->textureFacesP;
    m->textureFacesM = this->textureFacesM;
    m->textureFacesN = this->textureFacesN;
    m->texturesScaleX = this->texturesScaleX;
    m->texturesScaleY = this->texturesScaleY;
    m->texturesScaleZ = this->texturesScaleZ;
    m->textureRotationY = this->textureRotationY;
    m->textureDirection = this->textureDirection;
    m->textureSpeed = this->textureSpeed;
    m->textureTransU = this->textureTransU;
    m->textureTransV = this->textureTransV;
    m->vertexBones = this->vertexBones;
    m->triangleBones = this->triangleBones;
    m->boneVertices = this->boneVertices;
    m->boneTriangles = this->boneTriangles;
    m->vertexNormals = this->vertexNormals;
    m->triangleNormals = this->triangleNormals;
    m->ambient = this->ambient;
    m->contrast = this->contrast;
    return m;
}

// client!gb.a (IIIBSB)I
jint RawModel::addTriangle(jint vertexA, jint vertexB, jint vertexC, jshort color, jbyte alpha) {
    this->triangleVertexA[this->triangleCount] = vertexA;
    this->triangleVertexB[this->triangleCount] = vertexB;
    this->triangleVertexC[this->triangleCount] = vertexC;
    this->triangleInfo[this->triangleCount] = (jbyte)1;
    this->triangleTextureIndex[this->triangleCount] = (jbyte)-1;
    this->triangleColors[this->triangleCount] = color;
    this->triangleTextures[this->triangleCount] = (jshort)-1;
    this->triangleAlpha[this->triangleCount] = alpha;
    return this->triangleCount++;
}

// client!gb.c (I)V
void RawModel::rotateX(jint angle) {
    jint sin = RawModel::SIN[angle];
    jint cos = RawModel::COS[angle];
    for (jint v = 0; v < this->vertexCount; v++) {
        jint temp = (this->vertexY[v] * cos - this->vertexZ[v] * sin) >> 16;
        this->vertexZ[v] = (this->vertexY[v] * sin + this->vertexZ[v] * cos) >> 16;
        this->vertexY[v] = temp;
    }
    this->invalidate();
}

// client!gb.j ()V
void RawModel::invalidate() {
    this->vertexNormals = nullptr;
    this->mergedNormals = nullptr;
    this->triangleNormals = nullptr;
    this->boundsValid = false;
}

// client!gb.c (IIIII)Lclient!ak;
jvm::Ref<Model> RawModel::createModel(jint ambient, jint contrast, jint lightX, jint lightY, jint lightZ) {
    if (GlRenderer::enabled) {
        jvm::Ref<GlModel> model = jvm::jnew<GlModel>(jvm::Ref<RawModel>(this), ambient, contrast, true);
        model->createBones();
        return model;
    } else {
        return jvm::jnew<SoftwareModel>(jvm::Ref<RawModel>(this), ambient, contrast, lightX, lightY, lightZ);
    }
}

// client!gb.b ()I
jint RawModel::getMinY() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->minY;
}

// client!gb.k ()V
void RawModel::resetBones() {
    this->vertexBones = nullptr;
    this->triangleBones = nullptr;
    this->boneVertices = nullptr;
    this->boneTriangles = nullptr;
}

// client!gb.a (Lclient!th;IIIZ)V
void RawModel::mergeNormals(jvm::Ref<Entity> other, jint offsetX, jint offsetY, jint offsetZ, jboolean markTriangles) {
    jvm::Ref<RawModel> m = jvm::jcast<RawModel>(other);
    m->calculateBounds();
    m->calculateNormals();
    RawModel::mergeGeneration++;
    jint mergeCount = 0;
    jvm::JArray<jint> otherVertexX = m->vertexX;
    jint otherVertexCount = m->vertexCount;
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        jvm::Ref<VertexNormal> normal = this->vertexNormals[i];
        if (normal->magnitude != 0) {
            jint adjustedY = this->vertexY[i] - offsetY;
            if (adjustedY >= m->minY && adjustedY <= m->maxY) {
                jint adjustedX = this->vertexX[i] - offsetX;
                if (adjustedX >= m->minX && adjustedX <= m->maxX) {
                    jint adjustedZ = this->vertexZ[i] - offsetZ;
                    if (adjustedZ >= m->minZ && adjustedZ <= m->maxZ) {
                        for (jint j = 0; j < otherVertexCount; j++) {
                            jvm::Ref<VertexNormal> otherNormal = m->vertexNormals[j];
                            if (adjustedX == otherVertexX[j] && adjustedZ == m->vertexZ[j] && adjustedY == m->vertexY[j] && otherNormal->magnitude != 0) {
                                if (this->mergedNormals == nullptr) {
                                    this->mergedNormals = jvm::JArray<jvm::Ref<VertexNormal> >(this->vertexCount);
                                }
                                if (m->mergedNormals == nullptr) {
                                    m->mergedNormals = jvm::JArray<jvm::Ref<VertexNormal> >(otherVertexCount);
                                }
                                jvm::Ref<VertexNormal> merged = this->mergedNormals[i];
                                if (merged == nullptr) {
                                    merged = this->mergedNormals[i] = jvm::jnew<VertexNormal>(normal);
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
                                RawModel::mergedVertexTagsA[i] = RawModel::mergeGeneration;
                                RawModel::mergedVertexTagsB[j] = RawModel::mergeGeneration;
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
    for (i = 0; i < this->triangleCount; i++) {
        if (RawModel::mergedVertexTagsA[this->triangleVertexA[i]] == RawModel::mergeGeneration && RawModel::mergedVertexTagsA[this->triangleVertexB[i]] == RawModel::mergeGeneration && RawModel::mergedVertexTagsA[this->triangleVertexC[i]] == RawModel::mergeGeneration) {
            if (this->triangleInfo == nullptr) {
                this->triangleInfo = jvm::JArray<jbyte>(this->triangleCount);
            }
            this->triangleInfo[i] = (jbyte)2;
        }
    }
    for (i = 0; i < m->triangleCount; i++) {
        if (RawModel::mergedVertexTagsB[m->triangleVertexA[i]] == RawModel::mergeGeneration && RawModel::mergedVertexTagsB[m->triangleVertexB[i]] == RawModel::mergeGeneration && RawModel::mergedVertexTagsB[m->triangleVertexC[i]] == RawModel::mergeGeneration) {
            if (m->triangleInfo == nullptr) {
                m->triangleInfo = jvm::JArray<jbyte>(m->triangleCount);
            }
            m->triangleInfo[i] = (jbyte)2;
        }
    }
}

// client!gb.d (I)V
void RawModel::rotate256() {
    jint sin = RawModel::SIN[256];
    jint cos = RawModel::COS[256];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint y = (this->vertexZ[i] * sin + this->vertexX[i] * cos) >> 16;
        this->vertexZ[i] = (this->vertexZ[i] * cos - this->vertexX[i] * sin) >> 16;
        this->vertexX[i] = y;
    }
    this->invalidate();
}

// client!gb.l ()V
void RawModel::createBones() {
    jvm::JArray<jint> bonesLen;
    jint maxBone = 0;
    jint temp = 0;
    jint i = 0;
    jint bone = 0;
    if (this->vertexBones != nullptr) {
        bonesLen = jvm::JArray<jint>(256);
        maxBone = 0;
        for (i = 0; i < this->vertexCount; i++) {
            bone = this->vertexBones[i];
            temp = bonesLen[bone]++;
            if (bone > maxBone) {
                maxBone = bone;
            }
        }
        this->boneVertices = jvm::JArray<jvm::JArray<jint> >(maxBone + 1);
        for (i = 0; i <= maxBone; i++) {
            this->boneVertices[i] = jvm::JArray<jint>(bonesLen[i]);
            bonesLen[i] = 0;
        }
        i = 0;
        while (i < this->vertexCount) {
            bone = this->vertexBones[i];
            [&]() -> jint { jvm::JArray<jint> seq1 = this->boneVertices[bone]; jint seq2 = bonesLen[bone]++; return seq1[seq2] = i++; }();
        }
        this->vertexBones = nullptr;
    }
    if (this->triangleBones == nullptr) {
        return;
    }
    bonesLen = jvm::JArray<jint>(256);
    maxBone = 0;
    for (i = 0; i < this->triangleCount; i++) {
        bone = this->triangleBones[i];
        temp = bonesLen[bone]++;
        if (bone > maxBone) {
            maxBone = bone;
        }
    }
    this->boneTriangles = jvm::JArray<jvm::JArray<jint> >(maxBone + 1);
    for (i = 0; i <= maxBone; i++) {
        this->boneTriangles[i] = jvm::JArray<jint>(bonesLen[i]);
        bonesLen[i] = 0;
    }
    i = 0;
    while (i < this->triangleCount) {
        bone = this->triangleBones[i];
        [&]() -> jint { jvm::JArray<jint> seq3 = this->boneTriangles[bone]; jint seq4 = bonesLen[bone]++; return seq3[seq4] = i++; }();
    }
    this->triangleBones = nullptr;
}

// client!gb.d (III)V
void RawModel::rotateXYZ(jint rotX, jint rotY, jint rotZ) {
    jint sin = 0;
    jint cos = 0;
    jint v = 0;
    jint temp = 0;
    if (rotZ != 0) {
        sin = RawModel::SIN[rotZ];
        cos = RawModel::COS[rotZ];
        for (v = 0; v < this->vertexCount; v++) {
            temp = (this->vertexY[v] * sin + this->vertexX[v] * cos) >> 16;
            this->vertexY[v] = (this->vertexY[v] * cos - this->vertexX[v] * sin) >> 16;
            this->vertexX[v] = temp;
        }
    }
    if (rotX != 0) {
        sin = RawModel::SIN[rotX];
        cos = RawModel::COS[rotX];
        for (v = 0; v < this->vertexCount; v++) {
            temp = (this->vertexY[v] * cos - this->vertexZ[v] * sin) >> 16;
            this->vertexZ[v] = (this->vertexY[v] * sin + this->vertexZ[v] * cos) >> 16;
            this->vertexY[v] = temp;
        }
    }
    if (rotY == 0) {
        return;
    }
    sin = RawModel::SIN[rotY];
    cos = RawModel::COS[rotY];
    for (v = 0; v < this->vertexCount; v++) {
        temp = (this->vertexZ[v] * sin + this->vertexX[v] * cos) >> 16;
        this->vertexZ[v] = (this->vertexZ[v] * cos - this->vertexX[v] * sin) >> 16;
        this->vertexX[v] = temp;
    }
}

// client!gb.e (III)I
jint RawModel::addOrReuseGroundVertex(jint x, jint z) {
    for (jint i = 0; i < this->vertexCount; i++) {
        if (this->vertexX[i] == x && this->vertexY[i] == 0 && this->vertexZ[i] == z) {
            return i;
        }
    }
    this->vertexX[this->vertexCount] = x;
    this->vertexY[this->vertexCount] = 0;
    this->vertexZ[this->vertexCount] = z;
    return this->vertexCount++;
}

// client!gb.b (SS)V
void RawModel::recolor(jshort src, jshort dest) {
    for (jint i = 0; i < this->triangleCount; i++) {
        if (this->triangleColors[i] == src) {
            this->triangleColors[i] = dest;
        }
    }
}

// client!gb.b ([B)V
void RawModel::decodeOld(jvm::JArray<jbyte> src) {
    jboolean hasTriangleInfo = false;
    jboolean hasTextures = false;
    jvm::Ref<Buffer> buffer1 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer2 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer3 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer4 = jvm::jnew<Buffer>(src);
    jvm::Ref<Buffer> buffer5 = jvm::jnew<Buffer>(src);
    buffer1->offset = src.length() - 18;
    jint vertexCount = buffer1->g2();
    jint triangleCount = buffer1->g2();
    jint texturedCount = buffer1->g1();
    jint hasInfo = buffer1->g1();
    jint hasPriorities = buffer1->g1();
    jint hasAlpha = buffer1->g1();
    jint hasTriangleBones = buffer1->g1();
    jint hasVertexBones = buffer1->g1();
    jint dxDataLength = buffer1->g2();
    jint dyDataLength = buffer1->g2();
    jint dzDataLength = buffer1->g2();
    jint vertexIndexDataLength = buffer1->g2();
    jint offset = vertexCount;
    jint triangleTypeDataOffset = offset;
    offset += triangleCount;
    jint trianglePriorityDataOffset = offset;
    if (hasPriorities == 255) {
        offset += triangleCount;
    }
    jint triangleBonesDataOffset = offset;
    if (hasTriangleBones == 1) {
        offset += triangleCount;
    }
    jint triangleInfoDataOffset = offset;
    if (hasInfo == 1) {
        offset += triangleCount;
    }
    jint vertexBonesOffset = offset;
    if (hasVertexBones == 1) {
        offset += vertexCount;
    }
    jint triangleAlphaDataOffset = offset;
    if (hasAlpha == 1) {
        offset += triangleCount;
    }
    jint vertexIndexDataOffset = offset;
    offset += vertexIndexDataLength;
    jint triangleColorDataOffset = offset;
    offset += triangleCount * 2;
    jint pmnDataOffset = offset;
    offset += texturedCount * 6;
    jint dxDataOffset = offset;
    offset += dxDataLength;
    jint dyDataOffset = offset;
    offset += dyDataLength;
    jint dzDataOffset = offset;
    this->vertexCount = vertexCount;
    this->triangleCount = triangleCount;
    this->texturedCount = texturedCount;
    this->vertexX = jvm::JArray<jint>(vertexCount);
    this->vertexY = jvm::JArray<jint>(vertexCount);
    this->vertexZ = jvm::JArray<jint>(vertexCount);
    this->triangleVertexA = jvm::JArray<jint>(triangleCount);
    this->triangleVertexB = jvm::JArray<jint>(triangleCount);
    this->triangleVertexC = jvm::JArray<jint>(triangleCount);
    if (texturedCount > 0) {
        this->textureTypes = jvm::JArray<jbyte>(texturedCount);
        this->textureFacesP = jvm::JArray<jshort>(texturedCount);
        this->textureFacesM = jvm::JArray<jshort>(texturedCount);
        this->textureFacesN = jvm::JArray<jshort>(texturedCount);
    }
    if (hasVertexBones == 1) {
        this->vertexBones = jvm::JArray<jint>(vertexCount);
    }
    if (hasInfo == 1) {
        this->triangleInfo = jvm::JArray<jbyte>(triangleCount);
        this->triangleTextureIndex = jvm::JArray<jbyte>(triangleCount);
        this->triangleTextures = jvm::JArray<jshort>(triangleCount);
    }
    if (hasPriorities == 255) {
        this->trianglePriorities = jvm::JArray<jbyte>(triangleCount);
    } else {
        this->priority = (jbyte)hasPriorities;
    }
    if (hasAlpha == 1) {
        this->triangleAlpha = jvm::JArray<jbyte>(triangleCount);
    }
    if (hasTriangleBones == 1) {
        this->triangleBones = jvm::JArray<jint>(triangleCount);
    }
    this->triangleColors = jvm::JArray<jshort>(triangleCount);
    buffer1->offset = 0;
    buffer2->offset = dxDataOffset;
    buffer3->offset = dyDataOffset;
    buffer4->offset = dzDataOffset;
    buffer5->offset = vertexBonesOffset;
    jint prevVertexX = 0;
    jint prevVertexY = 0;
    jint prevVertexZ = 0;
    for (jint v = 0; v < vertexCount; v++) {
        jint flags = buffer1->g1();
        jint dx = 0;
        if ((flags & 0x1) != 0) {
            dx = buffer2->gsmart();
        }
        jint dy = 0;
        if ((flags & 0x2) != 0) {
            dy = buffer3->gsmart();
        }
        jint dz = 0;
        if ((flags & 0x4) != 0) {
            dz = buffer4->gsmart();
        }
        this->vertexX[v] = prevVertexX + dx;
        this->vertexY[v] = prevVertexY + dy;
        this->vertexZ[v] = prevVertexZ + dz;
        prevVertexX = this->vertexX[v];
        prevVertexY = this->vertexY[v];
        prevVertexZ = this->vertexZ[v];
        if (hasVertexBones == 1) {
            this->vertexBones[v] = buffer5->g1();
        }
    }
    buffer1->offset = triangleColorDataOffset;
    buffer2->offset = triangleInfoDataOffset;
    buffer3->offset = trianglePriorityDataOffset;
    buffer4->offset = triangleAlphaDataOffset;
    buffer5->offset = triangleBonesDataOffset;
    for (jint t = 0; t < triangleCount; t++) {
        this->triangleColors[t] = (jshort)buffer1->g2();
        if (hasInfo == 1) {
            jint flags = buffer2->g1();
            if ((flags & 0x1) == 1) {
                this->triangleInfo[t] = (jbyte)1;
                hasTriangleInfo = true;
            } else {
                this->triangleInfo[t] = (jbyte)0;
            }
            if ((flags & 0x2) == 2) {
                this->triangleTextureIndex[t] = (jbyte)(flags >> 2);
                this->triangleTextures[t] = this->triangleColors[t];
                this->triangleColors[t] = (jshort)127;
                if (this->triangleTextures[t] != -1) {
                    hasTextures = true;
                }
            } else {
                this->triangleTextureIndex[t] = (jbyte)-1;
                this->triangleTextures[t] = (jshort)-1;
            }
        }
        if (hasPriorities == 255) {
            this->trianglePriorities[t] = buffer3->g1b();
        }
        if (hasAlpha == 1) {
            this->triangleAlpha[t] = buffer4->g1b();
        }
        if (hasTriangleBones == 1) {
            this->triangleBones[t] = buffer5->g1();
        }
    }
    buffer1->offset = vertexIndexDataOffset;
    buffer2->offset = triangleTypeDataOffset;
    jint a = 0;
    jint b = 0;
    jint c = 0;
    jint last = 0;
    for (jint t = 0; t < triangleCount; t++) {
        jint type = buffer2->g1();
        if (type == 1) {
            a = buffer1->gsmart() + last;
            b = buffer1->gsmart() + a;
            c = buffer1->gsmart() + b;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b;
            this->triangleVertexC[t] = c;
        } else if (type == 2) {
            b = c;
            c = buffer1->gsmart() + last;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b;
            this->triangleVertexC[t] = c;
        } else if (type == 3) {
            a = c;
            c = buffer1->gsmart() + last;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b;
            this->triangleVertexC[t] = c;
        } else if (type == 4) {
            jint b0 = a;
            a = b;
            b = b0;
            c = buffer1->gsmart() + last;
            last = c;
            this->triangleVertexA[t] = a;
            this->triangleVertexB[t] = b0;
            this->triangleVertexC[t] = c;
        }
    }
    buffer1->offset = pmnDataOffset;
    for (jint t = 0; t < texturedCount; t++) {
        this->textureTypes[t] = (jbyte)0;
        this->textureFacesP[t] = (jshort)buffer1->g2();
        this->textureFacesM[t] = (jshort)buffer1->g2();
        this->textureFacesN[t] = (jshort)buffer1->g2();
    }
    if (this->triangleTextureIndex != nullptr) {
        jboolean hasFaceTextures = false;
        for (jint i = 0; i < triangleCount; i++) {
            jint index = this->triangleTextureIndex[i] & 0xFF;
            if (index != 255) {
                if ((this->textureFacesP[index] & 0xFFFF) == this->triangleVertexA[i] && (this->textureFacesM[index] & 0xFFFF) == this->triangleVertexB[i] && (this->textureFacesN[index] & 0xFFFF) == this->triangleVertexC[i]) {
                    this->triangleTextureIndex[i] = (jbyte)-1;
                } else {
                    hasFaceTextures = true;
                }
            }
        }
        if (!hasFaceTextures) {
            this->triangleTextureIndex = nullptr;
        }
    }
    if (!hasTextures) {
        this->triangleTextures = nullptr;
    }
    if (!hasTriangleInfo) {
        this->triangleInfo = nullptr;
    }
}

// client!gb.m ()V
void RawModel::rotateCounterClockwiseXY() {
    for (jint v = 0; v < this->vertexCount; v++) {
        jint temp = this->vertexZ[v];
        this->vertexZ[v] = this->vertexX[v];
        this->vertexX[v] = -temp;
    }
    this->invalidate();
}

// static initializers, in Java's textual order
void RawModel::clinit() {
    SIN = MathUtils::sin;
    COS = MathUtils::cos;
    mergedVertexTagsA = jvm::JArray<jint>(10000);
    mergedVertexTagsB = jvm::JArray<jint>(10000);
}


} // namespace rt4
