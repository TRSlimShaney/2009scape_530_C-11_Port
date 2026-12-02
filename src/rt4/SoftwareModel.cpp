// rt4/SoftwareModel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SoftwareModel.h"

#include <cmath>

#include "rt4/ArrayUtils.h"
#include "rt4/ColorUtils.h"
#include "rt4/GlModel.h"
#include "rt4/MathUtils.h"
#include "rt4/MiniMenu.h"
#include "rt4/Model.h"
#include "rt4/ParticleSystem.h"
#include "rt4/Player.h"
#include "rt4/Rasteriser.h"
#include "rt4/RawModel.h"
#include "rt4/TextureProvider.h"
#include "rt4/TriangleNormal.h"
#include "rt4/VertexNormal.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SoftwareModel ---------------------------------------------------------

jvm::Ref<SoftwareModel> SoftwareModel::locCopyTarget;
jvm::Ref<SoftwareModel> SoftwareModel::entityCopyTarget;
jvm::Ref<SoftwareModel> SoftwareModel::animCopyTarget;
jvm::JArray<jboolean> SoftwareModel::projectTriangle;
jvm::JArray<jint> SoftwareModel::priorityTriangleCounts;
jvm::JArray<jint> SoftwareModel::clippedScreenX;
jvm::JArray<jint> SoftwareModel::vertexDepth;
jvm::JArray<jint> SoftwareModel::projectSceneZ;
jvm::JArray<jint> SoftwareModel::normalTrianglePriority;
jvm::JArray<jint> SoftwareModel::clippedScreenY;
jvm::JArray<jint> SoftwareModel::projectSceneY;
jvm::JArray<jint> SoftwareModel::vertexScreenY;
jvm::JArray<jint> SoftwareModel::clippedLightness;
jvm::JArray<jboolean> SoftwareModel::testTriangleX;
jvm::JArray<jvm::JArray<jint> > SoftwareModel::priorityTriangles;
jvm::JArray<jint> SoftwareModel::highTrianglePriority;
jvm::JArray<jint> SoftwareModel::vertexScreenX;
jvm::JArray<jint> SoftwareModel::lowTrianglePriority;
jvm::JArray<jint> SoftwareModel::projectSceneX;
jvm::JArray<jint> SoftwareModel::deferredTriangles;
jvm::JArray<jvm::JArray<jint> > SoftwareModel::overflowBucketTriangles;
jboolean SoftwareModel::useDepthSort = false;
jvm::JArray<jint> SoftwareModel::locCopyFaceColorA;
jvm::JArray<jshort> SoftwareModel::locCopyColors;
jvm::JArray<jbyte> SoftwareModel::locCopyAlpha;
jvm::JArray<jint> SoftwareModel::locCopyFaceColorB;
jvm::JArray<jint> SoftwareModel::locCopyFaceColorC;
jint SoftwareModel::originZ;
jint SoftwareModel::originY;
jint SoftwareModel::originX;
jvm::JArray<jint> SoftwareModel::triangleDepths;
jvm::JArray<jint> SoftwareModel::depthTriangles;
jvm::JArray<jvm::JArray<jint> > SoftwareModel::bucketTriangles;
jvm::JArray<jint> SoftwareModel::bucketCounts;
jvm::JArray<jint> SoftwareModel::overflowBucketCounts;
jvm::JArray<jint> SoftwareModel::entityCopyFaceColorC;
jvm::JArray<jint> SoftwareModel::entityCopyFaceColorA;
jvm::JArray<jbyte> SoftwareModel::entityCopyAlpha;
jvm::JArray<jint> SoftwareModel::entityCopyFaceColorB;
jvm::JArray<jshort> SoftwareModel::entityCopyColors;
jvm::JArray<jint> SoftwareModel::animCopyFaceColorC;
jvm::JArray<jshort> SoftwareModel::animCopyColors;
jvm::JArray<jint> SoftwareModel::animCopyFaceColorA;
jvm::JArray<jbyte> SoftwareModel::animCopyAlpha;
jvm::JArray<jint> SoftwareModel::animCopyFaceColorB;
jboolean SoftwareModel::originValid = false;
jint SoftwareModel::overflowBucketCount = 0;

// client!w.<init> ()V
SoftwareModel::SoftwareModel() {
}

// client!w.<init> (Lclient!gb;IIIII)V
SoftwareModel::SoftwareModel(jvm::Ref<RawModel> model, jint ambience, jint contrast, jint lightX, jint lightY, jint lightZ) {
    model->calculateNormals();
    model->createBones();
    this->vertexCount = model->vertexCount;
    this->vertexX = model->vertexX;
    this->vertexY = model->vertexY;
    this->vertexZ = model->vertexZ;
    this->triangleCount = model->triangleCount;
    this->triangleVertexA = model->triangleVertexA;
    this->triangleVertexB = model->triangleVertexB;
    this->triangleVertexC = model->triangleVertexC;
    this->trianglePriorities = model->trianglePriorities;
    this->triangleAlpha = model->triangleAlpha;
    this->priority = model->priority;
    this->triangleColors = model->triangleColors;
    this->boneVertices = model->boneVertices;
    this->boneTriangles = model->boneTriangles;
    this->triangleSources = model->triangleSources;
    this->vertexSources = model->vertexSources;
    jint lightMagnitude = jvm::d2i(std::sqrt((jdouble)(lightX * lightX + lightY * lightY + lightZ * lightZ)));
    jint contrastLight = (contrast * lightMagnitude) >> 8;
    this->faceColorA = jvm::JArray<jint>(this->triangleCount);
    this->faceColorB = jvm::JArray<jint>(this->triangleCount);
    this->triangleInfo = jvm::JArray<jint>(this->triangleCount);
    jint i = 0;
    if (model->triangleTextures == nullptr) {
        this->triangleTextures = nullptr;
    } else {
        this->triangleTextures = jvm::JArray<jshort>(this->triangleCount);
        for (i = 0; i < this->triangleCount; i++) {
            jshort texture = model->triangleTextures[i];
            if (texture != -1 && Rasteriser::textureProvider->isTextureRepeating((jint)texture)) {
                this->triangleTextures[i] = texture;
            } else {
                this->triangleTextures[i] = (jshort)-1;
            }
        }
    }
    if (model->texturedCount > 0 && model->triangleTextureIndex != nullptr) {
        jvm::JArray<jint> texRefCounts = jvm::JArray<jint>(model->texturedCount);
        jint texIdx = 0;
        for (texIdx = 0; texIdx < this->triangleCount; texIdx++) {
            if (model->triangleTextureIndex[texIdx] != -1) {
                texRefCounts[model->triangleTextureIndex[texIdx] & 0xFF]++;
            }
        }
        this->texturedFaceCount = 0;
        for (texIdx = 0; texIdx < model->texturedCount; texIdx++) {
            if (texRefCounts[texIdx] > 0 && model->textureTypes[texIdx] == 0) {
                this->texturedFaceCount++;
            }
        }
        this->textureFacesP = jvm::JArray<jint>(this->texturedFaceCount);
        this->textureFacesM = jvm::JArray<jint>(this->texturedFaceCount);
        this->textureFacesN = jvm::JArray<jint>(this->texturedFaceCount);
        texIdx = 0;
        jint j = 0;
        for (j = 0; j < model->texturedCount; j++) {
            if (texRefCounts[j] > 0 && model->textureTypes[j] == 0) {
                this->textureFacesP[texIdx] = model->textureFacesP[j] & 0xFFFF;
                this->textureFacesM[texIdx] = model->textureFacesM[j] & 0xFFFF;
                this->textureFacesN[texIdx] = model->textureFacesN[j] & 0xFFFF;
                texRefCounts[j] = texIdx++;
            } else {
                texRefCounts[j] = -1;
            }
        }
        this->triangleTextureIndex = jvm::JArray<jbyte>(this->triangleCount);
        for (j = 0; j < this->triangleCount; j++) {
            if (model->triangleTextureIndex[j] == -1) {
                this->triangleTextureIndex[j] = (jbyte)-1;
            } else {
                this->triangleTextureIndex[j] = (jbyte)texRefCounts[model->triangleTextureIndex[j] & 0xFF];
                if (this->triangleTextureIndex[j] == -1 && this->triangleTextures != nullptr) {
                    this->triangleTextures[j] = (jshort)-1;
                }
            }
        }
    }
    for (i = 0; i < this->triangleCount; i++) {
        jbyte renderType = 0;
        if (model->triangleInfo == nullptr) {
            renderType = (jbyte)0;
        } else {
            renderType = model->triangleInfo[i];
        }
        jbyte alpha = 0;
        if (model->triangleAlpha == nullptr) {
            alpha = (jbyte)0;
        } else {
            alpha = model->triangleAlpha[i];
        }
        jshort textureId = 0;
        if (this->triangleTextures == nullptr) {
            textureId = (jshort)-1;
        } else {
            textureId = this->triangleTextures[i];
        }
        if (alpha == -2) {
            renderType = (jbyte)3;
        }
        if (alpha == -1) {
            renderType = (jbyte)2;
        }
        jvm::Ref<VertexNormal> normal;
        jint lightness = 0;
        jvm::Ref<TriangleNormal> faceNormal;
        if (textureId == -1) {
            if (renderType == 0) {
                jint color = model->triangleColors[i] & 0xFFFF;
                if ((model->mergedNormals == nullptr) || (model->mergedNormals[this->triangleVertexA[i]] == nullptr)) {
                    normal = model->vertexNormals[this->triangleVertexA[i]];
                } else {
                    normal = model->mergedNormals[this->triangleVertexA[i]];
                }
                lightness = (ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude))) << 17;
                this->faceColorA[i] = lightness | ColorUtils::multiplyLightness2(color, lightness >> 17);
                if ((model->mergedNormals == nullptr) || (model->mergedNormals[this->triangleVertexB[i]] == nullptr)) {
                    normal = model->vertexNormals[this->triangleVertexB[i]];
                } else {
                    normal = model->mergedNormals[this->triangleVertexB[i]];
                }
                lightness = (ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude))) << 17;
                this->faceColorB[i] = lightness | ColorUtils::multiplyLightness2(color, lightness >> 17);
                if ((model->mergedNormals == nullptr) || (model->mergedNormals[this->triangleVertexC[i]] == nullptr)) {
                    normal = model->vertexNormals[this->triangleVertexC[i]];
                } else {
                    normal = model->mergedNormals[this->triangleVertexC[i]];
                }
                lightness = (ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude))) << 17;
                this->triangleInfo[i] = lightness | ColorUtils::multiplyLightness2(color, lightness >> 17);
            } else if (renderType == 1) {
                faceNormal = model->triangleNormals[i];
                lightness = (ambience + jvm::idiv((lightX * faceNormal->x + lightY * faceNormal->y + lightZ * faceNormal->z), (contrastLight + contrastLight / 2))) << 17;
                this->faceColorA[i] = lightness | ColorUtils::multiplyLightness2(model->triangleColors[i] & 0xFFFF, lightness >> 17);
                this->triangleInfo[i] = -1;
            } else if (renderType == 3) {
                this->faceColorA[i] = 128;
                this->triangleInfo[i] = -1;
            } else {
                this->triangleInfo[i] = -2;
            }
        } else if (renderType == 0) {
            if ((model->mergedNormals == nullptr) || (model->mergedNormals[this->triangleVertexA[i]] == nullptr)) {
                normal = model->vertexNormals[this->triangleVertexA[i]];
            } else {
                normal = model->mergedNormals[this->triangleVertexA[i]];
            }
            lightness = ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude));
            this->faceColorA[i] = ColorUtils::clampLightness(lightness);
            if ((model->mergedNormals == nullptr) || (model->mergedNormals[this->triangleVertexB[i]] == nullptr)) {
                normal = model->vertexNormals[this->triangleVertexB[i]];
            } else {
                normal = model->mergedNormals[this->triangleVertexB[i]];
            }
            lightness = ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude));
            this->faceColorB[i] = ColorUtils::clampLightness(lightness);
            if ((model->mergedNormals == nullptr) || (model->mergedNormals[this->triangleVertexC[i]] == nullptr)) {
                normal = model->vertexNormals[this->triangleVertexC[i]];
            } else {
                normal = model->mergedNormals[this->triangleVertexC[i]];
            }
            lightness = ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude));
            this->triangleInfo[i] = ColorUtils::clampLightness(lightness);
        } else if (renderType == 1) {
            faceNormal = model->triangleNormals[i];
            lightness = ambience + jvm::idiv((lightX * faceNormal->x + lightY * faceNormal->y + lightZ * faceNormal->z), (contrastLight + contrastLight / 2));
            this->faceColorA[i] = ColorUtils::clampLightness(lightness);
            this->triangleInfo[i] = -1;
        } else {
            this->triangleInfo[i] = -2;
        }
    }
}

// client!w.<init> ([Lclient!w;I)V
SoftwareModel::SoftwareModel(jvm::JArray<jvm::Ref<SoftwareModel> > models, jint count) {
    jboolean hasPriorities = false;
    jboolean hasAlpha = false;
    jboolean hasTextures = false;
    jboolean hasTextureIndex = false;
    this->vertexCount = 0;
    this->triangleCount = 0;
    this->texturedFaceCount = 0;
    this->priority = (jbyte)-1;
    jint i = 0;
    jvm::Ref<SoftwareModel> subModel;
    for (i = 0; i < count; i++) {
        subModel = models[i];
        if (subModel != nullptr) {
            this->vertexCount += subModel->vertexCount;
            this->triangleCount += subModel->triangleCount;
            this->texturedFaceCount += subModel->texturedFaceCount;
            if (subModel->trianglePriorities == nullptr) {
                if (this->priority == -1) {
                    this->priority = subModel->priority;
                }
                if (this->priority != subModel->priority) {
                    hasPriorities = true;
                }
            } else {
                hasPriorities = true;
            }
            hasAlpha |= subModel->triangleAlpha != nullptr;
            hasTextures |= subModel->triangleTextures != nullptr;
            hasTextureIndex |= subModel->triangleTextureIndex != nullptr;
        }
    }
    this->vertexX = jvm::JArray<jint>(this->vertexCount);
    this->vertexY = jvm::JArray<jint>(this->vertexCount);
    this->vertexZ = jvm::JArray<jint>(this->vertexCount);
    this->triangleVertexA = jvm::JArray<jint>(this->triangleCount);
    this->triangleVertexB = jvm::JArray<jint>(this->triangleCount);
    this->triangleVertexC = jvm::JArray<jint>(this->triangleCount);
    this->faceColorA = jvm::JArray<jint>(this->triangleCount);
    this->faceColorB = jvm::JArray<jint>(this->triangleCount);
    this->triangleInfo = jvm::JArray<jint>(this->triangleCount);
    if (hasPriorities) {
        this->trianglePriorities = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (hasAlpha) {
        this->triangleAlpha = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (hasTextures) {
        this->triangleTextures = jvm::JArray<jshort>(this->triangleCount);
    }
    if (hasTextureIndex) {
        this->triangleTextureIndex = jvm::JArray<jbyte>(this->triangleCount);
    }
    if (this->texturedFaceCount > 0) {
        this->textureFacesP = jvm::JArray<jint>(this->texturedFaceCount);
        this->textureFacesM = jvm::JArray<jint>(this->texturedFaceCount);
        this->textureFacesN = jvm::JArray<jint>(this->texturedFaceCount);
    }
    this->triangleColors = jvm::JArray<jshort>(this->triangleCount);
    this->vertexCount = 0;
    this->triangleCount = 0;
    this->texturedFaceCount = 0;
    for (i = 0; i < count; i++) {
        subModel = models[i];
        if (subModel != nullptr) {
            jint j = 0;
            for (j = 0; j < subModel->triangleCount; j++) {
                this->triangleVertexA[this->triangleCount] = subModel->triangleVertexA[j] + this->vertexCount;
                this->triangleVertexB[this->triangleCount] = subModel->triangleVertexB[j] + this->vertexCount;
                this->triangleVertexC[this->triangleCount] = subModel->triangleVertexC[j] + this->vertexCount;
                this->faceColorA[this->triangleCount] = subModel->faceColorA[j];
                this->faceColorB[this->triangleCount] = subModel->faceColorB[j];
                this->triangleInfo[this->triangleCount] = subModel->triangleInfo[j];
                this->triangleColors[this->triangleCount] = subModel->triangleColors[j];
                if (hasPriorities) {
                    if (subModel->trianglePriorities == nullptr) {
                        this->trianglePriorities[this->triangleCount] = subModel->priority;
                    } else {
                        this->trianglePriorities[this->triangleCount] = subModel->trianglePriorities[j];
                    }
                }
                if (hasAlpha && subModel->triangleAlpha != nullptr) {
                    this->triangleAlpha[this->triangleCount] = subModel->triangleAlpha[j];
                }
                if (hasTextures) {
                    if (subModel->triangleTextures == nullptr) {
                        this->triangleTextures[this->triangleCount] = (jshort)-1;
                    } else {
                        this->triangleTextures[this->triangleCount] = subModel->triangleTextures[j];
                    }
                }
                if (hasTextureIndex) {
                    if ((subModel->triangleTextureIndex == nullptr) || (subModel->triangleTextureIndex[j] == -1)) {
                        this->triangleTextureIndex[this->triangleCount] = (jbyte)-1;
                    } else {
                        this->triangleTextureIndex[this->triangleCount] = (jbyte)(subModel->triangleTextureIndex[j] + this->texturedFaceCount);
                    }
                }
                this->triangleCount++;
            }
            for (j = 0; j < subModel->texturedFaceCount; j++) {
                this->textureFacesP[this->texturedFaceCount] = subModel->textureFacesP[j] + this->vertexCount;
                this->textureFacesM[this->texturedFaceCount] = subModel->textureFacesM[j] + this->vertexCount;
                this->textureFacesN[this->texturedFaceCount] = subModel->textureFacesN[j] + this->vertexCount;
                this->texturedFaceCount++;
            }
            for (j = 0; j < subModel->vertexCount; j++) {
                this->vertexX[this->vertexCount] = subModel->vertexX[j];
                this->vertexY[this->vertexCount] = subModel->vertexY[j];
                this->vertexZ[this->vertexCount] = subModel->vertexZ[j];
                this->vertexCount++;
            }
        }
    }
}

SoftwareModel::~SoftwareModel() {
}

// client!w.m ()V
void SoftwareModel::enableDepthSortMode() {
    SoftwareModel::useDepthSort = true;
    SoftwareModel::triangleDepths = jvm::JArray<jint>(4096);
    SoftwareModel::depthTriangles = jvm::JArray<jint>(4096);
    SoftwareModel::bucketCounts = nullptr;
    SoftwareModel::bucketTriangles = nullptr;
    SoftwareModel::overflowBucketCounts = nullptr;
    SoftwareModel::overflowBucketTriangles = nullptr;
}

// client!w.o ()V
void SoftwareModel::enableBucketSortMode() {
    SoftwareModel::useDepthSort = false;
    SoftwareModel::triangleDepths = nullptr;
    SoftwareModel::depthTriangles = nullptr;
    SoftwareModel::bucketCounts = jvm::JArray<jint>(1600);
    SoftwareModel::bucketTriangles = jvm::newArray2D<jint>(1600, 64);
    SoftwareModel::overflowBucketCounts = jvm::JArray<jint>(32);
    SoftwareModel::overflowBucketTriangles = jvm::newArray2D<jint>(32, 512);
}

// client!w.e (I)V
void SoftwareModel::drawTriangle(jint index) {
    if (SoftwareModel::projectTriangle[index]) {
        this->drawProjectedTriangle(index);
        return;
    }
    jint a = this->triangleVertexA[index];
    jint b = this->triangleVertexB[index];
    jint c = this->triangleVertexC[index];
    Rasteriser::testX = SoftwareModel::testTriangleX[index];
    if (this->triangleAlpha == nullptr) {
        Rasteriser::alpha = 0;
    } else {
        Rasteriser::alpha = this->triangleAlpha[index] & 0xFF;
    }
    if (this->triangleTextures != nullptr && this->triangleTextures[index] != -1) {
        jint tA = 0;
        jint tB = 0;
        jint tC = 0;
        if ((this->triangleTextureIndex == nullptr) || (this->triangleTextureIndex[index] == -1)) {
            tA = a;
            tB = b;
            tC = c;
        } else {
            jint texIdx = this->triangleTextureIndex[index] & 0xFF;
            tA = this->textureFacesP[texIdx];
            tB = this->textureFacesM[texIdx];
            tC = this->textureFacesN[texIdx];
        }
        if (this->triangleInfo[index] == -1) {
            Rasteriser::fillTexturedAlphaTriangle(SoftwareModel::vertexScreenY[a], SoftwareModel::vertexScreenY[b], SoftwareModel::vertexScreenY[c], SoftwareModel::vertexScreenX[a], SoftwareModel::vertexScreenX[b], SoftwareModel::vertexScreenX[c], this->faceColorA[index], this->faceColorA[index], this->faceColorA[index], SoftwareModel::projectSceneX[tA], SoftwareModel::projectSceneX[tB], SoftwareModel::projectSceneX[tC], SoftwareModel::projectSceneY[tA], SoftwareModel::projectSceneY[tB], SoftwareModel::projectSceneY[tC], SoftwareModel::projectSceneZ[tA], SoftwareModel::projectSceneZ[tB], SoftwareModel::projectSceneZ[tC], (jint)this->triangleTextures[index]);
        } else {
            Rasteriser::fillTexturedAlphaTriangle(SoftwareModel::vertexScreenY[a], SoftwareModel::vertexScreenY[b], SoftwareModel::vertexScreenY[c], SoftwareModel::vertexScreenX[a], SoftwareModel::vertexScreenX[b], SoftwareModel::vertexScreenX[c], this->faceColorA[index], this->faceColorB[index], this->triangleInfo[index], SoftwareModel::projectSceneX[tA], SoftwareModel::projectSceneX[tB], SoftwareModel::projectSceneX[tC], SoftwareModel::projectSceneY[tA], SoftwareModel::projectSceneY[tB], SoftwareModel::projectSceneY[tC], SoftwareModel::projectSceneZ[tA], SoftwareModel::projectSceneZ[tB], SoftwareModel::projectSceneZ[tC], (jint)this->triangleTextures[index]);
        }
    } else if (this->triangleInfo[index] == -1) {
        Rasteriser::fillTriangle(SoftwareModel::vertexScreenY[a], SoftwareModel::vertexScreenY[b], SoftwareModel::vertexScreenY[c], SoftwareModel::vertexScreenX[a], SoftwareModel::vertexScreenX[b], SoftwareModel::vertexScreenX[c], Rasteriser::palette[this->faceColorA[index] & 0xFFFF]);
    } else {
        Rasteriser::fillGouraudTriangle(SoftwareModel::vertexScreenY[a], SoftwareModel::vertexScreenY[b], SoftwareModel::vertexScreenY[c], SoftwareModel::vertexScreenX[a], SoftwareModel::vertexScreenX[b], SoftwareModel::vertexScreenX[c], this->faceColorA[index] & 0xFFFF, this->faceColorB[index] & 0xFFFF, this->triangleInfo[index] & 0xFFFF);
    }
}

// client!w.e ()V
void SoftwareModel::rotate180() {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] = -this->vertexX[i];
        this->vertexZ[i] = -this->vertexZ[i];
    }
    this->boundsValid = false;
}

// client!w.n ()V
void SoftwareModel::recalculateTriangleColors() {
    for (jint i = 0; i < this->triangleCount; i++) {
        jshort texture = this->triangleTextures == nullptr ? (jshort)-1 : this->triangleTextures[i];
        if (texture == -1) {
            jint color = this->triangleColors[i] & 0xFFFF;
            jint packed = 0;
            if (this->triangleInfo[i] == -1) {
                packed = this->faceColorA[i] & -131072;
                this->faceColorA[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
            } else if (this->triangleInfo[i] != -2) {
                packed = this->faceColorA[i] & -131072;
                this->faceColorA[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
                packed = this->faceColorB[i] & -131072;
                this->faceColorB[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
                packed = this->triangleInfo[i] & -131072;
                this->triangleInfo[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
            }
        }
    }
}

// client!w.k ()I
jint SoftwareModel::getMinZ() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->minZ;
}

// client!w.b ()I
jint SoftwareModel::getMinY() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->minY;
}

// client!w.a (ZZLclient!w;[B[S[I[I[I)Lclient!ak;
jvm::Ref<Model> SoftwareModel::copy(jboolean shareAlpha, jboolean shareColors, jvm::Ref<SoftwareModel> model, jvm::JArray<jbyte> alphaBuffer, jvm::JArray<jshort> colorsBuffer, jvm::JArray<jint> faceColorABuffer, jvm::JArray<jint> faceColorBBuffer, jvm::JArray<jint> infoBuffer) {
    model->vertexCount = this->vertexCount;
    model->triangleCount = this->triangleCount;
    model->texturedFaceCount = this->texturedFaceCount;
    if ((model->vertexX == nullptr) || (model->vertexX.length() < this->vertexCount)) {
        model->vertexX = jvm::JArray<jint>(this->vertexCount + 100);
        model->vertexY = jvm::JArray<jint>(this->vertexCount + 100);
        model->vertexZ = jvm::JArray<jint>(this->vertexCount + 100);
    }
    jint i = 0;
    for (i = 0; i < this->vertexCount; i++) {
        model->vertexX[i] = this->vertexX[i];
        model->vertexY[i] = this->vertexY[i];
        model->vertexZ[i] = this->vertexZ[i];
    }
    if (shareAlpha) {
        model->triangleAlpha = this->triangleAlpha;
    } else {
        model->triangleAlpha = alphaBuffer;
        if (this->triangleAlpha == nullptr) {
            for (i = 0; i < this->triangleCount; i++) {
                model->triangleAlpha[i] = (jbyte)0;
            }
        } else {
            for (i = 0; i < this->triangleCount; i++) {
                model->triangleAlpha[i] = this->triangleAlpha[i];
            }
        }
    }
    if (shareColors) {
        model->triangleColors = this->triangleColors;
        model->faceColorA = this->faceColorA;
        model->faceColorB = this->faceColorB;
        model->triangleInfo = this->triangleInfo;
    } else {
        model->triangleColors = colorsBuffer;
        model->faceColorA = faceColorABuffer;
        model->faceColorB = faceColorBBuffer;
        model->triangleInfo = infoBuffer;
        for (i = 0; i < this->triangleCount; i++) {
            model->triangleColors[i] = this->triangleColors[i];
            model->faceColorA[i] = this->faceColorA[i];
            model->faceColorB[i] = this->faceColorB[i];
            model->triangleInfo[i] = this->triangleInfo[i];
        }
    }
    model->triangleVertexA = this->triangleVertexA;
    model->triangleVertexB = this->triangleVertexB;
    model->triangleVertexC = this->triangleVertexC;
    model->trianglePriorities = this->trianglePriorities;
    model->triangleTextureIndex = this->triangleTextureIndex;
    model->triangleTextures = this->triangleTextures;
    model->priority = this->priority;
    model->textureFacesP = this->textureFacesP;
    model->textureFacesM = this->textureFacesM;
    model->textureFacesN = this->textureFacesN;
    model->boneVertices = this->boneVertices;
    model->boneTriangles = this->boneTriangles;
    model->vertexSources = this->vertexSources;
    model->triangleSources = this->triangleSources;
    model->pickable = this->pickable;
    model->boundsValid = false;
    return model;
}

// client!w.d (I)V
void SoftwareModel::rotateX(jint angle) {
    jint sinAngle = MathUtils::sin[angle];
    jint cosAngle = MathUtils::cos[angle];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint newY = (this->vertexY[i] * cosAngle - this->vertexZ[i] * sinAngle) >> 16;
        this->vertexZ[i] = (this->vertexY[i] * sinAngle + this->vertexZ[i] * cosAngle) >> 16;
        this->vertexY[i] = newY;
    }
    this->boundsValid = false;
}

// client!w.d ()Z
jboolean SoftwareModel::hasAnimationBones() {
    if (this->boneVertices == nullptr) {
        return false;
    } else {
        SoftwareModel::originX = 0;
        SoftwareModel::originY = 0;
        SoftwareModel::originZ = 0;
        return true;
    }
}

// client!w.c (I)V
void SoftwareModel::rotateZ(jint angle) {
    jint sinAngle = MathUtils::sin[angle];
    jint cosAngle = MathUtils::cos[angle];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint newX = (this->vertexY[i] * sinAngle + this->vertexX[i] * cosAngle) >> 16;
        this->vertexY[i] = (this->vertexY[i] * cosAngle - this->vertexX[i] * sinAngle) >> 16;
        this->vertexX[i] = newX;
    }
    this->boundsValid = false;
}

// client!w.a (IIIIIIIIJILclient!ga;)V
void SoftwareModel::render(jint yaw, jint sinCameraPitch, jint cosCameraPitch, jint sinCameraYaw, jint cosCameraYaw, jint sceneX, jint sceneZ, jint sceneY, jlong key, jint plane, jvm::Ref<ParticleSystem> particleSystem) {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    jint a = (sceneY * cosCameraYaw - sceneX * sinCameraYaw) >> 16;
    jint b = (sceneZ * sinCameraPitch + a * cosCameraPitch) >> 16;
    jint c = b + ((this->lengthXZ * cosCameraPitch + this->maxY * sinCameraPitch) >> 16);
    jint d = b + ((-this->lengthXZ * cosCameraPitch + this->minY * sinCameraPitch) >> 16);
    if ((c <= 50) || (d >= 3500)) {
        return;
    }
    jint e = (sceneY * sinCameraYaw + sceneX * cosCameraYaw) >> 16;
    jint minScreenX = (e + this->lengthXZ) << 9;
    if (jvm::idiv(minScreenX, c) <= Rasteriser::screenLowerX) {
        return;
    }
    jint maxScreenX = (e - this->lengthXZ) << 9;
    if (jvm::idiv(maxScreenX, c) >= Rasteriser::screenUpperX) {
        return;
    }
    jint f = (sceneZ * cosCameraPitch - a * sinCameraPitch) >> 16;
    jint minScreenY = (f + ((this->lengthXZ * sinCameraPitch + this->maxY * cosCameraPitch) >> 16)) << 9;
    if (jvm::idiv(minScreenY, c) <= Rasteriser::screenLowerY) {
        return;
    }
    jint maxScreenY = (f + ((-this->lengthXZ * sinCameraPitch + this->minY * cosCameraPitch) >> 16)) << 9;
    if (jvm::idiv(maxScreenY, c) >= Rasteriser::screenUpperY) {
        return;
    }
    jboolean project1 = false;
    jboolean project2 = d <= 50;
    jboolean project = project2 || (this->texturedFaceCount > 0);
    jint cx = Rasteriser::centerX;
    jint cy = Rasteriser::centerY;
    jint yawsin = 0;
    jint yawcos = 0;
    if (yaw != 0) {
        yawsin = MathUtils::sin[yaw];
        yawcos = MathUtils::cos[yaw];
    }
    jboolean needsPicking = false;
    jint v = 0;
    jint x = 0;
    jint y = 0;
    jint z = 0;
    jboolean roofVisibilityLocPick = false;
    jboolean miniMenuPick = key > INT64_C(0);
    if ((miniMenuPick || roofVisibilityLocPick) && RawModel::allowInput && d > 0) {
        if (e > 0) {
            v = jvm::idiv(maxScreenX, c);
            y = jvm::idiv(minScreenX, d);
        } else {
            v = jvm::idiv(maxScreenX, d);
            y = jvm::idiv(minScreenX, c);
        }
        if (f > 0) {
            x = jvm::idiv(maxScreenY, c);
            z = jvm::idiv(minScreenY, d);
        } else {
            x = jvm::idiv(maxScreenY, d);
            z = jvm::idiv(minScreenY, c);
        }
        if (GlModel::pickScreenX >= v && GlModel::pickScreenX <= y && RawModel::pickScreenY >= x && RawModel::pickScreenY <= z) {
            v = 999999;
            y = -999999;
            x = 999999;
            z = -999999;
            jvm::JArray<jint> cornersX = jvm::JArray<jint>{(jint)this->minX, (jint)this->maxX, (jint)this->minX, (jint)this->maxX, (jint)this->minX, (jint)this->maxX, (jint)this->minX, (jint)this->maxX};
            jvm::JArray<jint> cornersZ = jvm::JArray<jint>{(jint)this->minZ, (jint)this->minZ, (jint)this->maxZ, (jint)this->maxZ, (jint)this->minZ, (jint)this->minZ, (jint)this->maxZ, (jint)this->maxZ};
            jvm::JArray<jint> cornersY = jvm::JArray<jint>{(jint)this->minY, (jint)this->minY, (jint)this->minY, (jint)this->minY, (jint)this->maxY, (jint)this->maxY, (jint)this->maxY, (jint)this->maxY};
            for (jint ci = 0; ci < 8; ci++) {
                jint bx = cornersX[ci];
                jint by = cornersY[ci];
                jint bz = cornersZ[ci];
                jint temp = 0;
                if (yaw != 0) {
                    temp = (bz * yawsin + bx * yawcos) >> 16;
                    bz = (bz * yawcos - bx * yawsin) >> 16;
                    bx = temp;
                }
                bx += sceneX;
                by += sceneZ;
                bz += sceneY;
                temp = (bz * sinCameraYaw + bx * cosCameraYaw) >> 16;
                bz = (bz * cosCameraYaw - bx * sinCameraYaw) >> 16;
                bx = temp;
                temp = (by * cosCameraPitch - bz * sinCameraPitch) >> 16;
                bz = (by * sinCameraPitch + bz * cosCameraPitch) >> 16;
                if (bz > 0) {
                    jint sx = jvm::idiv((bx << 9), bz);
                    jint sy = jvm::idiv((temp << 9), bz);
                    if (sx < v) {
                        v = sx;
                    }
                    if (sx > y) {
                        y = sx;
                    }
                    if (sy < x) {
                        x = sy;
                    }
                    if (sy > z) {
                        z = sy;
                    }
                }
            }
            if (GlModel::pickScreenX >= v && GlModel::pickScreenX <= y && RawModel::pickScreenY >= x && RawModel::pickScreenY <= z) {
                if (this->pickable) {
                    if (miniMenuPick) {
                        Model::pickResults[MiniMenu::pickResultCount++] = key;
                    }
                    if (roofVisibilityLocPick) {
                        (void)0;
                    }
                } else {
                    needsPicking = true;
                }
            }
        }
    }
    for (v = 0; v < this->vertexCount; v++) {
        x = this->vertexX[v];
        y = this->vertexY[v];
        z = this->vertexZ[v];
        jint w = 0;
        if (yaw != 0) {
            w = (z * yawsin + x * yawcos) >> 16;
            z = (z * yawcos - x * yawsin) >> 16;
            x = w;
        }
        x += sceneX;
        y += sceneZ;
        z += sceneY;
        w = (z * sinCameraYaw + x * cosCameraYaw) >> 16;
        z = (z * cosCameraYaw - x * sinCameraYaw) >> 16;
        x = w;
        w = (y * cosCameraPitch - z * sinCameraPitch) >> 16;
        z = (y * sinCameraPitch + z * cosCameraPitch) >> 16;
        SoftwareModel::vertexDepth[v] = z - b;
        if (z >= 50) {
            SoftwareModel::vertexScreenX[v] = cx + jvm::idiv((x << 9), z);
            SoftwareModel::vertexScreenY[v] = cy + jvm::idiv((w << 9), z);
        } else {
            SoftwareModel::vertexScreenX[v] = -5000;
            project1 = true;
        }
        if (project) {
            SoftwareModel::projectSceneX[v] = x;
            SoftwareModel::projectSceneY[v] = w;
            SoftwareModel::projectSceneZ[v] = z;
        }
    }
    try {
        this->draw(project1, needsPicking, key, b - d, c - d + 2, plane, particleSystem);
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
    }
}

// client!w.a (II[[I[[IIIIZ)Lclient!w;
jvm::Ref<SoftwareModel> SoftwareModel::alignToTerrain(jint type, jint blendFactor, jvm::JArray<jvm::JArray<jint> > tileHeights, jvm::JArray<jvm::JArray<jint> > renderHeights, jint sceneX, jint baseHeight, jint sceneZ, jboolean makeCopy) {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    jint worldMinX = sceneX + this->minX;
    jint worldMaxX = sceneX + this->maxX;
    jint worldMinZ = sceneZ + this->minZ;
    jint worldMaxZ = sceneZ + this->maxZ;
    if (((type == 1) || (type == 2) || (type == 3) || (type == 5)) && ((worldMinX < 0) || ((worldMaxX + 128) >> 7 >= tileHeights.length()) || (worldMinZ < 0) || ((worldMaxZ + 128) >> 7 >= tileHeights[0].length()))) {
        return jvm::Ref<SoftwareModel>(this);
    }
    if ((type == 4) || (type == 5)) {
        if (renderHeights == nullptr) {
            return jvm::Ref<SoftwareModel>(this);
        }
        if ((worldMinX < 0) || ((worldMaxX + 128) >> 7 >= renderHeights.length()) || (worldMinZ < 0) || ((worldMaxZ + 128) >> 7 >= renderHeights[0].length())) {
            return jvm::Ref<SoftwareModel>(this);
        }
    } else {
        worldMinX >>= 7;
        worldMaxX = (worldMaxX + 127) >> 7;
        worldMinZ >>= 7;
        worldMaxZ = (worldMaxZ + 127) >> 7;
        if (tileHeights[worldMinX][worldMinZ] == baseHeight && tileHeights[worldMaxX][worldMinZ] == baseHeight && tileHeights[worldMinX][worldMaxZ] == baseHeight && tileHeights[worldMaxX][worldMaxZ] == baseHeight) {
            return jvm::Ref<SoftwareModel>(this);
        }
    }
    jvm::Ref<SoftwareModel> result;
    if (makeCopy) {
        result = jvm::jnew<SoftwareModel>();
        result->vertexCount = this->vertexCount;
        result->triangleCount = this->triangleCount;
        result->texturedFaceCount = this->texturedFaceCount;
        result->triangleVertexA = this->triangleVertexA;
        result->triangleVertexB = this->triangleVertexB;
        result->triangleVertexC = this->triangleVertexC;
        result->faceColorA = this->faceColorA;
        result->faceColorB = this->faceColorB;
        result->triangleInfo = this->triangleInfo;
        result->trianglePriorities = this->trianglePriorities;
        result->triangleTextureIndex = this->triangleTextureIndex;
        result->triangleTextures = this->triangleTextures;
        result->triangleColors = this->triangleColors;
        result->triangleAlpha = this->triangleAlpha;
        result->priority = this->priority;
        result->textureFacesP = this->textureFacesP;
        result->textureFacesM = this->textureFacesM;
        result->textureFacesN = this->textureFacesN;
        result->boneVertices = this->boneVertices;
        result->boneTriangles = this->boneTriangles;
        result->vertexSources = this->vertexSources;
        result->triangleSources = this->triangleSources;
        result->pickable = this->pickable;
        if (type == 3) {
            result->vertexX = ArrayUtils::copyOfNullable(this->vertexX);
            result->vertexY = ArrayUtils::copyOfNullable(this->vertexY);
            result->vertexZ = ArrayUtils::copyOfNullable(this->vertexZ);
        } else {
            result->vertexX = this->vertexX;
            result->vertexY = jvm::JArray<jint>(result->vertexCount);
            result->vertexZ = this->vertexZ;
        }
    } else {
        result = jvm::Ref<SoftwareModel>(this);
    }
    jint v = 0;
    jint wx = 0;
    jint wz = 0;
    jint fracX = 0;
    jint fracZ = 0;
    jint tileX = 0;
    jint tileZ = 0;
    jint heightA = 0;
    jint heightB = 0;
    jint height = 0;
    if (type == 1) {
        for (v = 0; v < result->vertexCount; v++) {
            wx = this->vertexX[v] + sceneX;
            wz = this->vertexZ[v] + sceneZ;
            fracX = wx & 0x7F;
            fracZ = wz & 0x7F;
            tileX = wx >> 7;
            tileZ = wz >> 7;
            heightA = (tileHeights[tileX][tileZ] * (128 - fracX) + tileHeights[tileX + 1][tileZ] * fracX) >> 7;
            heightB = (tileHeights[tileX][tileZ + 1] * (128 - fracX) + tileHeights[tileX + 1][tileZ + 1] * fracX) >> 7;
            height = (heightA * (128 - fracZ) + heightB * fracZ) >> 7;
            result->vertexY[v] = this->vertexY[v] + height - baseHeight;
        }
    } else {
        jint interpHeight = 0;
        if (type == 2) {
            for (v = 0; v < result->vertexCount; v++) {
                wx = jvm::idiv((this->vertexY[v] << 16), this->minY);
                if (wx < blendFactor) {
                    wz = this->vertexX[v] + sceneX;
                    fracX = this->vertexZ[v] + sceneZ;
                    fracZ = wz & 0x7F;
                    tileX = fracX & 0x7F;
                    tileZ = wz >> 7;
                    heightA = fracX >> 7;
                    heightB = (tileHeights[tileZ][heightA] * (128 - fracZ) + tileHeights[tileZ + 1][heightA] * fracZ) >> 7;
                    height = (tileHeights[tileZ][heightA + 1] * (128 - fracZ) + tileHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                    interpHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                    result->vertexY[v] = this->vertexY[v] + jvm::idiv((interpHeight - baseHeight) * (blendFactor - wx), blendFactor);
                } else {
                    result->vertexY[v] = this->vertexY[v];
                }
            }
        } else if (type == 3) {
            v = (blendFactor & 0xFF) * 4;
            wx = ((blendFactor >> 8) & 0xFF) * 4;
            result->alignToTerrain(tileHeights, sceneX, baseHeight, sceneZ, v, wx);
        } else if (type == 4) {
            v = this->maxY - this->minY;
            for (wx = 0; wx < this->vertexCount; wx++) {
                wz = this->vertexX[wx] + sceneX;
                fracX = this->vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightA = fracX >> 7;
                heightB = (renderHeights[tileZ][heightA] * (128 - fracZ) + renderHeights[tileZ + 1][heightA] * fracZ) >> 7;
                height = (renderHeights[tileZ][heightA + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                interpHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                result->vertexY[wx] = this->vertexY[wx] + interpHeight + v - baseHeight;
            }
        } else if (type == 5) {
            v = this->maxY - this->minY;
            for (wx = 0; wx < this->vertexCount; wx++) {
                wz = this->vertexX[wx] + sceneX;
                fracX = this->vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightA = fracX >> 7;
                heightB = (tileHeights[tileZ][heightA] * (128 - fracZ) + tileHeights[tileZ + 1][heightA] * fracZ) >> 7;
                height = (tileHeights[tileZ][heightA + 1] * (128 - fracZ) + tileHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                interpHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                heightB = (renderHeights[tileZ][heightA] * (128 - fracZ) + renderHeights[tileZ + 1][heightA] * fracZ) >> 7;
                height = (renderHeights[tileZ][heightA + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                jint renderHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                jint heightDiff = interpHeight - renderHeight;
                result->vertexY[wx] = ((jvm::idiv((this->vertexY[wx] << 8), v) * heightDiff) >> 8) - (baseHeight - interpHeight);
            }
        }
    }
    result->boundsValid = false;
    return result;
}

// client!w.i ()V
void SoftwareModel::rotateCounterClockwise() {
    for (jint i = 0; i < this->vertexCount; i++) {
        jint temp = this->vertexX[i];
        this->vertexX[i] = this->vertexZ[i];
        this->vertexZ[i] = -temp;
    }
    this->boundsValid = false;
}

// client!w.a (IIIIIIIJ)V
void SoftwareModel::setCamera(jint yaw, jint roll, jint pitch, jint offsetX, jint offsetY, jint offsetZ, jlong key) {
    try {
        if (!this->boundsValid) {
            this->calculateBounds();
        }
        jint cx = Rasteriser::centerX;
        jint cy = Rasteriser::centerY;
        jint sinZero = MathUtils::sin[0];
        jint cosZero = MathUtils::cos[0];
        jint sinYaw = MathUtils::sin[yaw];
        jint cosYaw = MathUtils::cos[yaw];
        jint sinRoll = MathUtils::sin[roll];
        jint cosRoll = MathUtils::cos[roll];
        jint sinPitch = MathUtils::sin[pitch];
        jint cosPitch = MathUtils::cos[pitch];
        jint cameraDist = (offsetY * sinPitch + offsetZ * cosPitch) >> 16;
        for (jint v = 0; v < this->vertexCount; v++) {
            jint x = this->vertexX[v];
            jint y = this->vertexY[v];
            jint z = this->vertexZ[v];
            jint temp = 0;
            if (roll != 0) {
                temp = (y * sinRoll + x * cosRoll) >> 16;
                y = (y * cosRoll - x * sinRoll) >> 16;
                x = temp;
            }
            if (yaw != 0) {
                temp = (z * sinYaw + x * cosYaw) >> 16;
                z = (z * cosYaw - x * sinYaw) >> 16;
                x = temp;
            }
            x += offsetX;
            y += offsetY;
            z += offsetZ;
            temp = (y * cosPitch - z * sinPitch) >> 16;
            z = (y * sinPitch + z * cosPitch) >> 16;
            SoftwareModel::vertexDepth[v] = z - cameraDist;
            SoftwareModel::vertexScreenX[v] = cx + jvm::idiv((x << 9), z);
            SoftwareModel::vertexScreenY[v] = cy + jvm::idiv((temp << 9), z);
            if (this->texturedFaceCount > 0) {
                SoftwareModel::projectSceneX[v] = x;
                SoftwareModel::projectSceneY[v] = temp;
                SoftwareModel::projectSceneZ[v] = z;
            }
        }
        this->draw(false, (key >= INT64_C(0)) || false, key, (jint)this->lengthXYZ, this->lengthXYZ << 1, Player::plane, nullptr);
    } catch (const jvm::RuntimeException&) {
    }
}

// client!w.g (I)V
void SoftwareModel::drawProjectedTriangle(jint index) {
    jint cx = Rasteriser::centerX;
    jint cy = Rasteriser::centerY;
    jint clipCount = 0;
    jint vertA = this->triangleVertexA[index];
    jint vertB = this->triangleVertexB[index];
    jint vertC = this->triangleVertexC[index];
    jint depthA = SoftwareModel::projectSceneZ[vertA];
    jint depthB = SoftwareModel::projectSceneZ[vertB];
    jint depthC = SoftwareModel::projectSceneZ[vertC];
    if (this->triangleAlpha == nullptr) {
        Rasteriser::alpha = 0;
    } else {
        Rasteriser::alpha = this->triangleAlpha[index] & 0xFF;
    }
    jint xA = 0;
    jint xB = 0;
    jint xC = 0;
    jint yA = 0;
    if (depthA >= 50) {
        SoftwareModel::clippedScreenX[0] = SoftwareModel::vertexScreenX[vertA];
        SoftwareModel::clippedScreenY[0] = SoftwareModel::vertexScreenY[vertA];
        clipCount++;
        SoftwareModel::clippedLightness[0] = this->faceColorA[index] & 0xFFFF;
    } else {
        xA = SoftwareModel::projectSceneX[vertA];
        xB = SoftwareModel::projectSceneY[vertA];
        xC = this->faceColorA[index] & 0xFFFF;
        if (depthC >= 50) {
            yA = (50 - depthA) * MathUtils::reciprical16[depthC - depthA];
            SoftwareModel::clippedScreenX[0] = cx + ((xA + (((SoftwareModel::projectSceneX[vertC] - xA) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedScreenY[0] = cy + ((xB + (((SoftwareModel::projectSceneY[vertC] - xB) * yA) >> 16)) << 9) / 50;
            clipCount++;
            SoftwareModel::clippedLightness[0] = xC + ((((this->triangleInfo[index] & 0xFFFF) - xC) * yA) >> 16);
        }
        if (depthB >= 50) {
            yA = (50 - depthA) * MathUtils::reciprical16[depthB - depthA];
            SoftwareModel::clippedScreenX[clipCount] = cx + ((xA + (((SoftwareModel::projectSceneX[vertB] - xA) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedScreenY[clipCount] = cy + ((xB + (((SoftwareModel::projectSceneY[vertB] - xB) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedLightness[clipCount++] = xC + ((((this->faceColorB[index] & 0xFFFF) - xC) * yA) >> 16);
        }
    }
    if (depthB >= 50) {
        SoftwareModel::clippedScreenX[clipCount] = SoftwareModel::vertexScreenX[vertB];
        SoftwareModel::clippedScreenY[clipCount] = SoftwareModel::vertexScreenY[vertB];
        SoftwareModel::clippedLightness[clipCount++] = this->faceColorB[index] & 0xFFFF;
    } else {
        xA = SoftwareModel::projectSceneX[vertB];
        xB = SoftwareModel::projectSceneY[vertB];
        xC = this->faceColorB[index] & 0xFFFF;
        if (depthA >= 50) {
            yA = (50 - depthB) * MathUtils::reciprical16[depthA - depthB];
            SoftwareModel::clippedScreenX[clipCount] = cx + ((xA + (((SoftwareModel::projectSceneX[vertA] - xA) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedScreenY[clipCount] = cy + ((xB + (((SoftwareModel::projectSceneY[vertA] - xB) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedLightness[clipCount++] = xC + ((((this->faceColorA[index] & 0xFFFF) - xC) * yA) >> 16);
        }
        if (depthC >= 50) {
            yA = (50 - depthB) * MathUtils::reciprical16[depthC - depthB];
            SoftwareModel::clippedScreenX[clipCount] = cx + ((xA + (((SoftwareModel::projectSceneX[vertC] - xA) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedScreenY[clipCount] = cy + ((xB + (((SoftwareModel::projectSceneY[vertC] - xB) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedLightness[clipCount++] = xC + ((((this->triangleInfo[index] & 0xFFFF) - xC) * yA) >> 16);
        }
    }
    if (depthC >= 50) {
        SoftwareModel::clippedScreenX[clipCount] = SoftwareModel::vertexScreenX[vertC];
        SoftwareModel::clippedScreenY[clipCount] = SoftwareModel::vertexScreenY[vertC];
        SoftwareModel::clippedLightness[clipCount++] = this->triangleInfo[index] & 0xFFFF;
    } else {
        xA = SoftwareModel::projectSceneX[vertC];
        xB = SoftwareModel::projectSceneY[vertC];
        xC = this->triangleInfo[index] & 0xFFFF;
        if (depthB >= 50) {
            yA = (50 - depthC) * MathUtils::reciprical16[depthB - depthC];
            SoftwareModel::clippedScreenX[clipCount] = cx + ((xA + (((SoftwareModel::projectSceneX[vertB] - xA) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedScreenY[clipCount] = cy + ((xB + (((SoftwareModel::projectSceneY[vertB] - xB) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedLightness[clipCount++] = xC + ((((this->faceColorB[index] & 0xFFFF) - xC) * yA) >> 16);
        }
        if (depthA >= 50) {
            yA = (50 - depthC) * MathUtils::reciprical16[depthA - depthC];
            SoftwareModel::clippedScreenX[clipCount] = cx + ((xA + (((SoftwareModel::projectSceneX[vertA] - xA) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedScreenY[clipCount] = cy + ((xB + (((SoftwareModel::projectSceneY[vertA] - xB) * yA) >> 16)) << 9) / 50;
            SoftwareModel::clippedLightness[clipCount++] = xC + ((((this->faceColorA[index] & 0xFFFF) - xC) * yA) >> 16);
        }
    }
    xA = SoftwareModel::clippedScreenX[0];
    xB = SoftwareModel::clippedScreenX[1];
    xC = SoftwareModel::clippedScreenX[2];
    yA = SoftwareModel::clippedScreenY[0];
    jint yB = SoftwareModel::clippedScreenY[1];
    jint yC = SoftwareModel::clippedScreenY[2];
    Rasteriser::testX = false;
    jint texVertA = 0;
    jint texVertB = 0;
    jint texVertC = 0;
    jint texIdx = 0;
    if (clipCount == 3) {
        if ((xA < 0) || (xB < 0) || (xC < 0) || (xA > Rasteriser::width) || (xB > Rasteriser::width) || (xC > Rasteriser::width)) {
            Rasteriser::testX = true;
        }
        if (this->triangleTextures != nullptr && this->triangleTextures[index] != -1) {
            if ((this->triangleTextureIndex == nullptr) || (this->triangleTextureIndex[index] == -1)) {
                texVertA = vertA;
                texVertB = vertB;
                texVertC = vertC;
            } else {
                texIdx = this->triangleTextureIndex[index] & 0xFF;
                texVertA = this->textureFacesP[texIdx];
                texVertB = this->textureFacesM[texIdx];
                texVertC = this->textureFacesN[texIdx];
            }
            if (this->triangleInfo[index] == -1) {
                Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, this->faceColorA[index], this->faceColorA[index], this->faceColorA[index], SoftwareModel::projectSceneX[texVertA], SoftwareModel::projectSceneX[texVertB], SoftwareModel::projectSceneX[texVertC], SoftwareModel::projectSceneY[texVertA], SoftwareModel::projectSceneY[texVertB], SoftwareModel::projectSceneY[texVertC], SoftwareModel::projectSceneZ[texVertA], SoftwareModel::projectSceneZ[texVertB], SoftwareModel::projectSceneZ[texVertC], (jint)this->triangleTextures[index]);
            } else {
                Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, SoftwareModel::clippedLightness[0], SoftwareModel::clippedLightness[1], SoftwareModel::clippedLightness[2], SoftwareModel::projectSceneX[texVertA], SoftwareModel::projectSceneX[texVertB], SoftwareModel::projectSceneX[texVertC], SoftwareModel::projectSceneY[texVertA], SoftwareModel::projectSceneY[texVertB], SoftwareModel::projectSceneY[texVertC], SoftwareModel::projectSceneZ[texVertA], SoftwareModel::projectSceneZ[texVertB], SoftwareModel::projectSceneZ[texVertC], (jint)this->triangleTextures[index]);
            }
        } else if (this->triangleInfo[index] == -1) {
            Rasteriser::fillTriangle(yA, yB, yC, xA, xB, xC, Rasteriser::palette[this->faceColorA[index] & 0xFFFF]);
        } else {
            Rasteriser::fillGouraudTriangle(yA, yB, yC, xA, xB, xC, SoftwareModel::clippedLightness[0], SoftwareModel::clippedLightness[1], SoftwareModel::clippedLightness[2]);
        }
    }
    if (clipCount != 4) {
        return;
    }
    if ((xA < 0) || (xB < 0) || (xC < 0) || (xA > Rasteriser::width) || (xB > Rasteriser::width) || (xC > Rasteriser::width) || (SoftwareModel::clippedScreenX[3] < 0) || (SoftwareModel::clippedScreenX[3] > Rasteriser::width)) {
        Rasteriser::testX = true;
    }
    if (this->triangleTextures != nullptr && this->triangleTextures[index] != -1) {
        if ((this->triangleTextureIndex == nullptr) || (this->triangleTextureIndex[index] == -1)) {
            texVertA = vertA;
            texVertB = vertB;
            texVertC = vertC;
        } else {
            texIdx = this->triangleTextureIndex[index] & 0xFF;
            texVertA = this->textureFacesP[texIdx];
            texVertB = this->textureFacesM[texIdx];
            texVertC = this->textureFacesN[texIdx];
        }
        jshort texture = this->triangleTextures[index];
        if (this->triangleInfo[index] == -1) {
            Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, this->faceColorA[index], this->faceColorA[index], this->faceColorA[index], SoftwareModel::projectSceneX[texVertA], SoftwareModel::projectSceneX[texVertB], SoftwareModel::projectSceneX[texVertC], SoftwareModel::projectSceneY[texVertA], SoftwareModel::projectSceneY[texVertB], SoftwareModel::projectSceneY[texVertC], SoftwareModel::projectSceneZ[texVertA], SoftwareModel::projectSceneZ[texVertB], SoftwareModel::projectSceneZ[texVertC], (jint)texture);
            Rasteriser::fillTexturedAlphaTriangle(yA, yC, SoftwareModel::clippedScreenY[3], xA, xC, SoftwareModel::clippedScreenX[3], this->faceColorA[index], this->faceColorA[index], this->faceColorA[index], SoftwareModel::projectSceneX[texVertA], SoftwareModel::projectSceneX[texVertB], SoftwareModel::projectSceneX[texVertC], SoftwareModel::projectSceneY[texVertA], SoftwareModel::projectSceneY[texVertB], SoftwareModel::projectSceneY[texVertC], SoftwareModel::projectSceneZ[texVertA], SoftwareModel::projectSceneZ[texVertB], SoftwareModel::projectSceneZ[texVertC], (jint)texture);
        } else {
            Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, SoftwareModel::clippedLightness[0], SoftwareModel::clippedLightness[1], SoftwareModel::clippedLightness[2], SoftwareModel::projectSceneX[texVertA], SoftwareModel::projectSceneX[texVertB], SoftwareModel::projectSceneX[texVertC], SoftwareModel::projectSceneY[texVertA], SoftwareModel::projectSceneY[texVertB], SoftwareModel::projectSceneY[texVertC], SoftwareModel::projectSceneZ[texVertA], SoftwareModel::projectSceneZ[texVertB], SoftwareModel::projectSceneZ[texVertC], (jint)texture);
            Rasteriser::fillTexturedAlphaTriangle(yA, yC, SoftwareModel::clippedScreenY[3], xA, xC, SoftwareModel::clippedScreenX[3], SoftwareModel::clippedLightness[0], SoftwareModel::clippedLightness[2], SoftwareModel::clippedLightness[3], SoftwareModel::projectSceneX[texVertA], SoftwareModel::projectSceneX[texVertB], SoftwareModel::projectSceneX[texVertC], SoftwareModel::projectSceneY[texVertA], SoftwareModel::projectSceneY[texVertB], SoftwareModel::projectSceneY[texVertC], SoftwareModel::projectSceneZ[texVertA], SoftwareModel::projectSceneZ[texVertB], SoftwareModel::projectSceneZ[texVertC], (jint)texture);
        }
    } else if (this->triangleInfo[index] == -1) {
        texVertA = Rasteriser::palette[this->faceColorA[index] & 0xFFFF];
        Rasteriser::fillTriangle(yA, yB, yC, xA, xB, xC, texVertA);
        Rasteriser::fillTriangle(yA, yC, SoftwareModel::clippedScreenY[3], xA, xC, SoftwareModel::clippedScreenX[3], texVertA);
    } else {
        Rasteriser::fillGouraudTriangle(yA, yB, yC, xA, xB, xC, SoftwareModel::clippedLightness[0], SoftwareModel::clippedLightness[1], SoftwareModel::clippedLightness[2]);
        Rasteriser::fillGouraudTriangle(yA, yC, SoftwareModel::clippedScreenY[3], xA, xC, SoftwareModel::clippedScreenX[3], SoftwareModel::clippedLightness[0], SoftwareModel::clippedLightness[2], SoftwareModel::clippedLightness[3]);
    }
}

// client!w.c ()I
jint SoftwareModel::getMaxZ() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->maxZ;
}

// client!w.b (III)V
void SoftwareModel::resize(jint scaleX, jint scaleY, jint scaleZ) {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] = this->vertexX[i] * scaleX / 128;
        this->vertexY[i] = this->vertexY[i] * scaleY / 128;
        this->vertexZ[i] = this->vertexZ[i] * scaleZ / 128;
    }
    this->boundsValid = false;
}

// client!w.a (ZZZ)Lclient!ak;
jvm::Ref<Model> SoftwareModel::copyForAnimation(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals) {
    if (!shareAlpha && SoftwareModel::animCopyAlpha.length() < this->triangleCount) {
        SoftwareModel::animCopyAlpha = jvm::JArray<jbyte>(this->triangleCount + 100);
    }
    if (!shareColors && SoftwareModel::animCopyColors.length() < this->triangleCount) {
        SoftwareModel::animCopyFaceColorA = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::animCopyFaceColorB = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::animCopyFaceColorC = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::animCopyColors = jvm::JArray<jshort>(this->triangleCount + 100);
    }
    return this->copy(shareAlpha, shareColors, SoftwareModel::animCopyTarget, SoftwareModel::animCopyAlpha, SoftwareModel::animCopyColors, SoftwareModel::animCopyFaceColorA, SoftwareModel::animCopyFaceColorB, SoftwareModel::animCopyFaceColorC);
}

// client!w.j ()I
jint SoftwareModel::getLengthXZ() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->lengthXZ;
}

// client!w.a (Lclient!ak;)Lclient!ak;
jvm::Ref<Model> SoftwareModel::mergeWith(jvm::Ref<Model> source) {
    return jvm::jnew<SoftwareModel>(jvm::JArray<jvm::Ref<SoftwareModel> >{jvm::Ref<SoftwareModel>(this), jvm::jcast<SoftwareModel>(source)}, 2);
}

// client!w.g ()I
jint SoftwareModel::getMaxX() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->maxX;
}

// client!w.f ()V
void SoftwareModel::resetAfterAnimation() {
    if (this->colorsModified) {
        this->recalculateTriangleColors();
        this->colorsModified = false;
    }
    this->boundsValid = false;
}

// client!w.b (I)V
void SoftwareModel::rotateY(jint angle) {
    jint sinAngle = MathUtils::sin[angle];
    jint cosAngle = MathUtils::cos[angle];
    for (jint i = 0; i < this->vertexCount; i++) {
        jint newX = (this->vertexZ[i] * sinAngle + this->vertexX[i] * cosAngle) >> 16;
        this->vertexZ[i] = (this->vertexZ[i] * cosAngle - this->vertexX[i] * sinAngle) >> 16;
        this->vertexX[i] = newX;
    }
    this->boundsValid = false;
}

// client!w.a (I[IIIIZ)V
void SoftwareModel::transformBone(jint transformType, jvm::JArray<jint> labels, jint transformX, jint transformY, jint transformZ, jboolean delayed) {
    jint labelCount = labels.length();
    jint count = 0;
    jint i = 0;
    jint vertIdx = 0;
    jint sinAngle = 0;
    if (transformType == 0) {
        count = 0;
        SoftwareModel::originX = 0;
        SoftwareModel::originY = 0;
        SoftwareModel::originZ = 0;
        for (i = 0; i < labelCount; i++) {
            jint label = labels[i];
            if (label < this->boneVertices.length()) {
                jvm::JArray<jint> vertices = this->boneVertices[label];
                for (vertIdx = 0; vertIdx < vertices.length(); vertIdx++) {
                    sinAngle = vertices[vertIdx];
                    SoftwareModel::originX += this->vertexX[sinAngle];
                    SoftwareModel::originY += this->vertexY[sinAngle];
                    SoftwareModel::originZ += this->vertexZ[sinAngle];
                    count++;
                }
            }
        }
        if (count > 0) {
            SoftwareModel::originX = jvm::idiv(SoftwareModel::originX, count) + transformX;
            SoftwareModel::originY = jvm::idiv(SoftwareModel::originY, count) + transformY;
            SoftwareModel::originZ = jvm::idiv(SoftwareModel::originZ, count) + transformZ;
        } else {
            SoftwareModel::originX = transformX;
            SoftwareModel::originY = transformY;
            SoftwareModel::originZ = transformZ;
        }
        return;
    }
    jvm::JArray<jint> boneVerts;
    jint k = 0;
    if (transformType == 1) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                boneVerts = this->boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    this->vertexX[vertIdx] += transformX;
                    this->vertexY[vertIdx] += transformY;
                    this->vertexZ[vertIdx] += transformZ;
                }
            }
        }
        return;
    }
    jint cosAngle = 0;
    jint temp = 0;
    if (transformType == 2) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                boneVerts = this->boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    this->vertexX[vertIdx] -= SoftwareModel::originX;
                    this->vertexY[vertIdx] -= SoftwareModel::originY;
                    this->vertexZ[vertIdx] -= SoftwareModel::originZ;
                    if (transformZ != 0) {
                        sinAngle = MathUtils::sin[transformZ];
                        cosAngle = MathUtils::cos[transformZ];
                        temp = (this->vertexY[vertIdx] * sinAngle + this->vertexX[vertIdx] * cosAngle + 32767) >> 16;
                        this->vertexY[vertIdx] = (this->vertexY[vertIdx] * cosAngle + 32767 - this->vertexX[vertIdx] * sinAngle) >> 16;
                        this->vertexX[vertIdx] = temp;
                    }
                    if (transformX != 0) {
                        sinAngle = MathUtils::sin[transformX];
                        cosAngle = MathUtils::cos[transformX];
                        temp = (this->vertexY[vertIdx] * cosAngle + 32767 - this->vertexZ[vertIdx] * sinAngle) >> 16;
                        this->vertexZ[vertIdx] = (this->vertexY[vertIdx] * sinAngle + this->vertexZ[vertIdx] * cosAngle + 32767) >> 16;
                        this->vertexY[vertIdx] = temp;
                    }
                    if (transformY != 0) {
                        sinAngle = MathUtils::sin[transformY];
                        cosAngle = MathUtils::cos[transformY];
                        temp = (this->vertexZ[vertIdx] * sinAngle + this->vertexX[vertIdx] * cosAngle + 32767) >> 16;
                        this->vertexZ[vertIdx] = (this->vertexZ[vertIdx] * cosAngle + 32767 - this->vertexX[vertIdx] * sinAngle) >> 16;
                        this->vertexX[vertIdx] = temp;
                    }
                    this->vertexX[vertIdx] += SoftwareModel::originX;
                    this->vertexY[vertIdx] += SoftwareModel::originY;
                    this->vertexZ[vertIdx] += SoftwareModel::originZ;
                }
            }
        }
    } else if (transformType == 3) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                boneVerts = this->boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    this->vertexX[vertIdx] -= SoftwareModel::originX;
                    this->vertexY[vertIdx] -= SoftwareModel::originY;
                    this->vertexZ[vertIdx] -= SoftwareModel::originZ;
                    this->vertexX[vertIdx] = this->vertexX[vertIdx] * transformX / 128;
                    this->vertexY[vertIdx] = this->vertexY[vertIdx] * transformY / 128;
                    this->vertexZ[vertIdx] = this->vertexZ[vertIdx] * transformZ / 128;
                    this->vertexX[vertIdx] += SoftwareModel::originX;
                    this->vertexY[vertIdx] += SoftwareModel::originY;
                    this->vertexZ[vertIdx] += SoftwareModel::originZ;
                }
            }
        }
    } else if (transformType == 5) {
        if (this->boneTriangles != nullptr && this->triangleAlpha != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneTriangles.length()) {
                    boneVerts = this->boneTriangles[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        sinAngle = (this->triangleAlpha[vertIdx] & 0xFF) + transformX * 8;
                        if (sinAngle < 0) {
                            sinAngle = 0;
                        } else if (sinAngle > 255) {
                            sinAngle = 255;
                        }
                        this->triangleAlpha[vertIdx] = (jbyte)sinAngle;
                    }
                }
            }
        }
    } else if (transformType == 7 && this->boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneTriangles.length()) {
                boneVerts = this->boneTriangles[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    sinAngle = this->triangleColors[vertIdx] & 0xFFFF;
                    cosAngle = (sinAngle >> 10) & 0x3F;
                    temp = (sinAngle >> 7) & 0x7;
                    jint lightness = sinAngle & 0x7F;
                    jint newHue = (cosAngle + transformX) & 0x3F;
                    temp += transformY;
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
                    this->triangleColors[vertIdx] = (jshort)((newHue << 10) | (temp << 7) | lightness);
                }
                this->colorsModified = true;
            }
        }
    }
}

// client!w.a (IIIIIIII)Z
jboolean SoftwareModel::pointWithinTriangle(jint x, jint y, jint yA, jint yB, jint yC, jint xA, jint xB, jint xC) {
    if (y < yA && y < yB && y < yC) {
        return false;
    } else if (y > yA && y > yB && y > yC) {
        return false;
    } else if (x < xA && x < xB && x < xC) {
        return false;
    } else {
        return (x <= xA) || (x <= xB) || (x <= xC);
    }
}

// client!w.c (ZZZ)Lclient!ak;
jvm::Ref<Model> SoftwareModel::copyForEntity(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals) {
    if (!shareAlpha && SoftwareModel::entityCopyAlpha.length() < this->triangleCount) {
        SoftwareModel::entityCopyAlpha = jvm::JArray<jbyte>(this->triangleCount + 100);
    }
    if (!shareColors && SoftwareModel::entityCopyColors.length() < this->triangleCount) {
        SoftwareModel::entityCopyFaceColorA = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::entityCopyFaceColorB = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::entityCopyFaceColorC = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::entityCopyColors = jvm::JArray<jshort>(this->triangleCount + 100);
    }
    return this->copy(shareAlpha, shareColors, SoftwareModel::entityCopyTarget, SoftwareModel::entityCopyAlpha, SoftwareModel::entityCopyColors, SoftwareModel::entityCopyFaceColorA, SoftwareModel::entityCopyFaceColorB, SoftwareModel::entityCopyFaceColorC);
}

// client!w.a (ZZJIILclient!ga;)V
void SoftwareModel::draw(jboolean projected, jboolean picking, jlong key, jint depthOffset, jint maxDepth, jint roofHidePlane, jvm::Ref<ParticleSystem> particleSystem) {
    if (maxDepth >= 1600) {
        return;
    }
    jint sortCount = 0;
    jint deferredCount = 0;
    jint i = 0;
    if (!SoftwareModel::useDepthSort) {
        for (i = 0; i < 1600; i++) {
            SoftwareModel::bucketCounts[i] = 0;
        }
        for (i = 0; i < 32; i++) {
            SoftwareModel::overflowBucketCounts[i] = 0;
        }
        SoftwareModel::overflowBucketCount = 0;
    }
    jint vertA = 0;
    jint vertB = 0;
    jint pri = 0;
    jint screenXA = 0;
    jint screenXB = 0;
    jint depth = 0;
    jint p = 0;
    jint n = 0;
    jint m = 0;
    for (i = 0; i < this->triangleCount; i++) {
        if (this->triangleInfo[i] != -2) {
            vertA = this->triangleVertexA[i];
            vertB = this->triangleVertexB[i];
            pri = this->triangleVertexC[i];
            screenXA = SoftwareModel::vertexScreenX[vertA];
            screenXB = SoftwareModel::vertexScreenX[vertB];
            jint screenXC = SoftwareModel::vertexScreenX[pri];
            if (projected && ((screenXA == -5000) || (screenXB == -5000) || (screenXC == -5000))) {
                depth = SoftwareModel::projectSceneX[vertA];
                p = SoftwareModel::projectSceneX[vertB];
                n = SoftwareModel::projectSceneX[pri];
                jint sceneYA = SoftwareModel::projectSceneY[vertA];
                m = SoftwareModel::projectSceneY[vertB];
                jint sceneYC = SoftwareModel::projectSceneY[pri];
                jint sceneZA = SoftwareModel::projectSceneZ[vertA];
                jint sceneZB = SoftwareModel::projectSceneZ[vertB];
                jint sceneZC = SoftwareModel::projectSceneZ[pri];
                depth -= p;
                jint dx2 = n - p;
                jint dy1 = sceneYA - m;
                jint dy2 = sceneYC - m;
                jint dz1 = sceneZA - sceneZB;
                jint dz2 = sceneZC - sceneZB;
                jint normalX = dy1 * dz2 - dz1 * dy2;
                jint normalY = dz1 * dx2 - depth * dz2;
                jint normalZ = depth * dy2 - dy1 * dx2;
                if (p * normalX + m * normalY + sceneZB * normalZ > 0) {
                    SoftwareModel::projectTriangle[i] = true;
                    if (SoftwareModel::useDepthSort) {
                        SoftwareModel::triangleDepths[sortCount] = (SoftwareModel::vertexDepth[vertA] + SoftwareModel::vertexDepth[vertB] + SoftwareModel::vertexDepth[pri]) / 3;
                        SoftwareModel::depthTriangles[sortCount++] = i;
                    } else {
                        jint bucketIdx = (SoftwareModel::vertexDepth[vertA] + SoftwareModel::vertexDepth[vertB] + SoftwareModel::vertexDepth[pri]) / 3 + depthOffset;
                        if (SoftwareModel::bucketCounts[bucketIdx] < 64) {
                            SoftwareModel::bucketTriangles[bucketIdx][SoftwareModel::bucketCounts[bucketIdx]++] = i;
                        } else {
                            jint overflow = SoftwareModel::bucketCounts[bucketIdx];
                            if (overflow == 64) {
                                if (SoftwareModel::overflowBucketCount == 512) {
                                    continue;
                                }
                                SoftwareModel::bucketCounts[bucketIdx] = overflow = SoftwareModel::overflowBucketCount++ + 65;
                            }
                            overflow -= 65;
                            SoftwareModel::overflowBucketTriangles[overflow][SoftwareModel::overflowBucketCounts[overflow]++] = i;
                        }
                    }
                }
            } else {
                if (picking && this->pointWithinTriangle(GlModel::pickScreenX + Rasteriser::centerX, RawModel::pickScreenY + Rasteriser::centerY, SoftwareModel::vertexScreenY[vertA], SoftwareModel::vertexScreenY[vertB], SoftwareModel::vertexScreenY[pri], screenXA, screenXB, screenXC)) {
                    if (key >= INT64_C(0)) {
                        Model::pickResults[MiniMenu::pickResultCount++] = key;
                    }
                    if (false) {
                        (void)0;
                    }
                    picking = false;
                }
                if ((screenXA - screenXB) * (SoftwareModel::vertexScreenY[pri] - SoftwareModel::vertexScreenY[vertB]) - (SoftwareModel::vertexScreenY[vertA] - SoftwareModel::vertexScreenY[vertB]) * (screenXC - screenXB) > 0) {
                    SoftwareModel::projectTriangle[i] = false;
                    SoftwareModel::testTriangleX[i] = (screenXA < 0) || (screenXB < 0) || (screenXC < 0) || (screenXA > Rasteriser::width) || (screenXB > Rasteriser::width) || (screenXC > Rasteriser::width);
                    if (SoftwareModel::useDepthSort) {
                        SoftwareModel::triangleDepths[sortCount] = (SoftwareModel::vertexDepth[vertA] + SoftwareModel::vertexDepth[vertB] + SoftwareModel::vertexDepth[pri]) / 3;
                        SoftwareModel::depthTriangles[sortCount++] = i;
                    } else {
                        depth = (SoftwareModel::vertexDepth[vertA] + SoftwareModel::vertexDepth[vertB] + SoftwareModel::vertexDepth[pri]) / 3 + depthOffset;
                        if (SoftwareModel::bucketCounts[depth] < 64) {
                            SoftwareModel::bucketTriangles[depth][SoftwareModel::bucketCounts[depth]++] = i;
                        } else {
                            p = SoftwareModel::bucketCounts[depth];
                            if (p == 64) {
                                if (SoftwareModel::overflowBucketCount == 512) {
                                    continue;
                                }
                                SoftwareModel::bucketCounts[depth] = p = SoftwareModel::overflowBucketCount++ + 65;
                            }
                            p -= 65;
                            SoftwareModel::overflowBucketTriangles[p][SoftwareModel::overflowBucketCounts[p]++] = i;
                        }
                    }
                }
            }
        }
    }
    if (SoftwareModel::useDepthSort) {
        ArrayUtils::sort(0, sortCount - 1, SoftwareModel::triangleDepths, SoftwareModel::depthTriangles);
        if (this->trianglePriorities == nullptr) {
            for (i = 0; i < sortCount; i++) {
                this->drawTriangle(SoftwareModel::depthTriangles[i]);
            }
            return;
        }
        for (i = 0; i < 12; i++) {
            SoftwareModel::priorityTriangleCounts[i] = 0;
            SoftwareModel::lowTrianglePriority[i] = 0;
        }
        for (i = 0; i < sortCount; i++) {
            vertA = SoftwareModel::depthTriangles[i];
            vertB = SoftwareModel::triangleDepths[i];
            jbyte t = this->trianglePriorities[vertA];
            screenXA = SoftwareModel::priorityTriangleCounts[t]++;
            SoftwareModel::priorityTriangles[t][screenXA] = vertA;
            if (t < 10) {
                SoftwareModel::lowTrianglePriority[t] += vertB;
            } else if (t == 10) {
                SoftwareModel::normalTrianglePriority[screenXA] = vertB;
            } else {
                SoftwareModel::highTrianglePriority[screenXA] = vertB;
            }
        }
    } else {
        jvm::JArray<jint> triBuffer;
        if (this->trianglePriorities == nullptr) {
            for (i = maxDepth - 1; i >= 0; i--) {
                vertA = SoftwareModel::bucketCounts[i];
                if (vertA > 0) {
                    vertB = vertA > 64 ? 64 : vertA;
                    triBuffer = SoftwareModel::bucketTriangles[i];
                    for (screenXA = 0; screenXA < vertB; screenXA++) {
                        screenXB = triBuffer[screenXA];
                        if (screenXB < 65536) {
                            this->drawTriangle(triBuffer[screenXA]);
                        }
                    }
                }
                if (vertA > 64) {
                    vertB = SoftwareModel::bucketCounts[i] - 64 - 1;
                    triBuffer = SoftwareModel::overflowBucketTriangles[vertB];
                    for (screenXA = 0; screenXA < SoftwareModel::overflowBucketCounts[vertB]; screenXA++) {
                        screenXB = triBuffer[screenXA];
                        if (screenXB < 65536) {
                            this->drawTriangle(triBuffer[screenXA]);
                        }
                    }
                }
            }
            return;
        }
        for (i = 0; i < 12; i++) {
            SoftwareModel::priorityTriangleCounts[i] = 0;
            SoftwareModel::lowTrianglePriority[i] = 0;
        }
        for (i = maxDepth - 1; i >= 0; i--) {
            vertA = SoftwareModel::bucketCounts[i];
            jbyte triPriority = 0;
            if (vertA > 0) {
                if (vertA > 64) {
                    vertB = 64;
                } else {
                    vertB = vertA;
                }
                triBuffer = SoftwareModel::bucketTriangles[i];
                for (screenXA = 0; screenXA < vertB; screenXA++) {
                    screenXB = triBuffer[screenXA];
                    if (screenXB < 65536) {
                        triPriority = this->trianglePriorities[screenXB];
                        depth = SoftwareModel::priorityTriangleCounts[triPriority]++;
                        SoftwareModel::priorityTriangles[triPriority][depth] = screenXB;
                        if (triPriority < 10) {
                            SoftwareModel::lowTrianglePriority[triPriority] += i;
                        } else if (triPriority == 10) {
                            SoftwareModel::normalTrianglePriority[depth] = i;
                        } else {
                            SoftwareModel::highTrianglePriority[depth] = i;
                        }
                    } else {
                        SoftwareModel::deferredTriangles[deferredCount++] = (screenXB >> 16) - 1;
                    }
                }
            }
            if (vertA > 64) {
                vertB = SoftwareModel::bucketCounts[i] - 64 - 1;
                triBuffer = SoftwareModel::overflowBucketTriangles[vertB];
                for (screenXA = 0; screenXA < SoftwareModel::overflowBucketCounts[vertB]; screenXA++) {
                    screenXB = triBuffer[screenXA];
                    if (screenXB < 65536) {
                        triPriority = this->trianglePriorities[screenXB];
                        depth = SoftwareModel::priorityTriangleCounts[triPriority]++;
                        SoftwareModel::priorityTriangles[triPriority][depth] = screenXB;
                        if (triPriority < 10) {
                            SoftwareModel::lowTrianglePriority[triPriority] += i;
                        } else if (triPriority == 10) {
                            SoftwareModel::normalTrianglePriority[depth] = i;
                        } else {
                            SoftwareModel::highTrianglePriority[depth] = i;
                        }
                    } else {
                        SoftwareModel::deferredTriangles[deferredCount++] = (screenXB >> 16) - 1;
                    }
                }
            }
        }
    }
    jint minPriority = 0;
    if ((SoftwareModel::priorityTriangleCounts[1] > 0) || (SoftwareModel::priorityTriangleCounts[2] > 0)) {
        minPriority = jvm::idiv((SoftwareModel::lowTrianglePriority[1] + SoftwareModel::lowTrianglePriority[2]), (SoftwareModel::priorityTriangleCounts[1] + SoftwareModel::priorityTriangleCounts[2]));
    }
    jint halfPriority = 0;
    if ((SoftwareModel::priorityTriangleCounts[3] > 0) || (SoftwareModel::priorityTriangleCounts[4] > 0)) {
        halfPriority = jvm::idiv((SoftwareModel::lowTrianglePriority[3] + SoftwareModel::lowTrianglePriority[4]), (SoftwareModel::priorityTriangleCounts[3] + SoftwareModel::priorityTriangleCounts[4]));
    }
    jint maxPriority = 0;
    if ((SoftwareModel::priorityTriangleCounts[6] > 0) || (SoftwareModel::priorityTriangleCounts[8] > 0)) {
        maxPriority = jvm::idiv((SoftwareModel::lowTrianglePriority[6] + SoftwareModel::lowTrianglePriority[8]), (SoftwareModel::priorityTriangleCounts[6] + SoftwareModel::priorityTriangleCounts[8]));
    }
    jint t = 0;
    jint priorityTriangleCount = SoftwareModel::priorityTriangleCounts[10];
    jvm::JArray<jint> triangles = SoftwareModel::priorityTriangles[10];
    jvm::JArray<jint> priorities = SoftwareModel::normalTrianglePriority;
    if (priorityTriangleCount == 0) {
        t = 0;
        priorityTriangleCount = SoftwareModel::priorityTriangleCounts[11];
        triangles = SoftwareModel::priorityTriangles[11];
        priorities = SoftwareModel::highTrianglePriority;
    }
    if (priorityTriangleCount > 0) {
        pri = priorities[0];
    } else {
        pri = -1000;
    }
    for (p = 0; p < 10; p++) {
        while (p == 0 && pri > minPriority) {
            this->drawTriangle(triangles[t++]);
            if (t == priorityTriangleCount && triangles != SoftwareModel::priorityTriangles[11]) {
                t = 0;
                priorityTriangleCount = SoftwareModel::priorityTriangleCounts[11];
                triangles = SoftwareModel::priorityTriangles[11];
                priorities = SoftwareModel::highTrianglePriority;
            }
            if (t < priorityTriangleCount) {
                pri = priorities[t];
            } else {
                pri = -1000;
            }
        }
        while (p == 3 && pri > halfPriority) {
            this->drawTriangle(triangles[t++]);
            if (t == priorityTriangleCount && triangles != SoftwareModel::priorityTriangles[11]) {
                t = 0;
                priorityTriangleCount = SoftwareModel::priorityTriangleCounts[11];
                triangles = SoftwareModel::priorityTriangles[11];
                priorities = SoftwareModel::highTrianglePriority;
            }
            if (t < priorityTriangleCount) {
                pri = priorities[t];
            } else {
                pri = -1000;
            }
        }
        while (p == 5 && pri > maxPriority) {
            this->drawTriangle(triangles[t++]);
            if (t == priorityTriangleCount && triangles != SoftwareModel::priorityTriangles[11]) {
                t = 0;
                priorityTriangleCount = SoftwareModel::priorityTriangleCounts[11];
                triangles = SoftwareModel::priorityTriangles[11];
                priorities = SoftwareModel::highTrianglePriority;
            }
            if (t < priorityTriangleCount) {
                pri = priorities[t];
            } else {
                pri = -1000;
            }
        }
        n = SoftwareModel::priorityTriangleCounts[p];
        jvm::JArray<jint> tris = SoftwareModel::priorityTriangles[p];
        for (m = 0; m < n; m++) {
            this->drawTriangle(tris[m]);
        }
    }
    while (pri != -1000) {
        this->drawTriangle(triangles[t++]);
        if (t == priorityTriangleCount && triangles != SoftwareModel::priorityTriangles[11]) {
            t = 0;
            triangles = SoftwareModel::priorityTriangles[11];
            priorityTriangleCount = SoftwareModel::priorityTriangleCounts[11];
            priorities = SoftwareModel::highTrianglePriority;
        }
        if (t < priorityTriangleCount) {
            pri = priorities[t];
        } else {
            pri = -1000;
        }
    }
}

// client!w.l ()V
void SoftwareModel::rotateClockwise() {
    for (jint i = 0; i < this->vertexCount; i++) {
        jint temp = this->vertexZ[i];
        this->vertexZ[i] = this->vertexX[i];
        this->vertexX[i] = -temp;
    }
    this->boundsValid = false;
}

// client!w.b (IIIIIIII)V
void SoftwareModel::renderOnInterface(jint yaw, jint roll, jint pitch, jint offsetX, jint offsetY, jint offsetZ, jint zoom) {
    try {
        if (!this->boundsValid) {
            this->calculateBounds();
        }
        jint cx = Rasteriser::centerX;
        jint cy = Rasteriser::centerY;
        jint sinZero = MathUtils::sin[0];
        jint cosZero = MathUtils::cos[0];
        jint sinYaw = MathUtils::sin[yaw];
        jint cosYaw = MathUtils::cos[yaw];
        jint sinRoll = MathUtils::sin[roll];
        jint cosRoll = MathUtils::cos[roll];
        jint sinPitch = MathUtils::sin[pitch];
        jint cosPitch = MathUtils::cos[pitch];
        jint cameraDist = (offsetY * sinPitch + offsetZ * cosPitch) >> 16;
        for (jint v = 0; v < this->vertexCount; v++) {
            jint x = this->vertexX[v];
            jint y = this->vertexY[v];
            jint z = this->vertexZ[v];
            jint temp = 0;
            if (roll != 0) {
                temp = (y * sinRoll + x * cosRoll) >> 16;
                y = (y * cosRoll - x * sinRoll) >> 16;
                x = temp;
            }
            if (yaw != 0) {
                temp = (z * sinYaw + x * cosYaw) >> 16;
                z = (z * cosYaw - x * sinYaw) >> 16;
                x = temp;
            }
            x += offsetX;
            y += offsetY;
            z += offsetZ;
            temp = (y * cosPitch - z * sinPitch) >> 16;
            z = (y * sinPitch + z * cosPitch) >> 16;
            SoftwareModel::vertexDepth[v] = z - cameraDist;
            SoftwareModel::vertexScreenX[v] = cx + jvm::idiv((x << 9), zoom);
            SoftwareModel::vertexScreenY[v] = cy + jvm::idiv((temp << 9), zoom);
            if (this->texturedFaceCount > 0) {
                SoftwareModel::projectSceneX[v] = x;
                SoftwareModel::projectSceneY[v] = temp;
                SoftwareModel::projectSceneZ[v] = z;
            }
        }
        this->draw(false, false, INT64_C(0), (jint)this->lengthXYZ, this->lengthXYZ << 1, Player::plane, nullptr);
    } catch (const jvm::RuntimeException&) {
    }
}

// client!w.p ()V
void SoftwareModel::calculateBounds() {
    jint minX = 32767;
    jint minY = 32767;
    jint minZ = 32767;
    jint maxX = -32768;
    jint maxY = -32768;
    jint maxZ = -32768;
    jint maxRadiusXZ = 0;
    jint maxRadiusXYZ = 0;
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
        jint radiusSq = x * x + z * z;
        if (radiusSq > maxRadiusXZ) {
            maxRadiusXZ = radiusSq;
        }
        radiusSq += y * y;
        if (radiusSq > maxRadiusXYZ) {
            maxRadiusXYZ = radiusSq;
        }
    }
    this->minX = (jshort)minX;
    this->maxX = (jshort)maxX;
    this->minY = (jshort)minY;
    this->maxY = (jshort)maxY;
    this->minZ = (jshort)minZ;
    this->maxZ = (jshort)maxZ;
    this->lengthXZ = (jshort)jvm::d2i((std::sqrt((jdouble)maxRadiusXZ) + 0.99));
    this->lengthXYZ = (jshort)jvm::d2i((std::sqrt((jdouble)maxRadiusXYZ) + 0.99));
    this->boundsValid = true;
}

// client!w.h ()I
jint SoftwareModel::getMinX() {
    if (!this->boundsValid) {
        this->calculateBounds();
    }
    return (jint)this->minX;
}

// client!w.a (I[IIIIZI[I)V
void SoftwareModel::transformMaskedBone(jint transformType, jvm::JArray<jint> labels, jint transformX, jint transformY, jint transformZ, jboolean delayed, jint mask, jvm::JArray<jint> matrix) {
    jint labelCount = labels.length();
    jint count = 0;
    jint i = 0;
    jint vertIdx = 0;
    jint value = 0;
    jint label = 0;
    if (transformType == 0) {
        count = 0;
        SoftwareModel::originX = 0;
        SoftwareModel::originY = 0;
        SoftwareModel::originZ = 0;
        for (i = 0; i < labelCount; i++) {
            label = labels[i];
            if (label < this->boneVertices.length()) {
                jvm::JArray<jint> vertices = this->boneVertices[label];
                for (vertIdx = 0; vertIdx < vertices.length(); vertIdx++) {
                    value = vertices[vertIdx];
                    if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[value]) != 0)) {
                        SoftwareModel::originX += this->vertexX[value];
                        SoftwareModel::originY += this->vertexY[value];
                        SoftwareModel::originZ += this->vertexZ[value];
                        count++;
                    }
                }
            }
        }
        if (count > 0) {
            SoftwareModel::originX = jvm::idiv(SoftwareModel::originX, count) + transformX;
            SoftwareModel::originY = jvm::idiv(SoftwareModel::originY, count) + transformY;
            SoftwareModel::originZ = jvm::idiv(SoftwareModel::originZ, count) + transformZ;
            SoftwareModel::originValid = true;
        } else {
            SoftwareModel::originX = transformX;
            SoftwareModel::originY = transformY;
            SoftwareModel::originZ = transformZ;
        }
        return;
    }
    jvm::JArray<jint> boneVerts;
    jint k = 0;
    if (transformType == 1) {
        if (matrix != nullptr) {
            count = (matrix[0] * transformX + matrix[1] * transformY + matrix[2] * transformZ + 16384) >> 15;
            i = (matrix[3] * transformX + matrix[4] * transformY + matrix[5] * transformZ + 16384) >> 15;
            label = (matrix[6] * transformX + matrix[7] * transformY + matrix[8] * transformZ + 16384) >> 15;
            transformX = count;
            transformY = i;
            transformZ = label;
        }
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneVertices.length()) {
                boneVerts = this->boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vertIdx]) != 0)) {
                        this->vertexX[vertIdx] += transformX;
                        this->vertexY[vertIdx] += transformY;
                        this->vertexZ[vertIdx] += transformZ;
                    }
                }
            }
        }
        return;
    }
    jint cosAngle = 0;
    jint rotA = 0;
    jint rotB = 0;
    jint cosY = 0;
    jint sinY = 0;
    jint cosZ = 0;
    jint sinZ = 0;
    jint sinXcosZ = 0;
    jint sinXsinZ = 0;
    jint py = 0;
    jint pz = 0;
    jint tx = 0;
    jint tz = 0;
    jint ox = 0;
    jint oy = 0;
    jint oz = 0;
    jvm::JArray<jint> boneVerts2;
    jint m = 0;
    jint vi = 0;
    jint rx = 0;
    jint ry = 0;
    jint rz = 0;
    if (transformType == 2) {
        if (matrix == nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < this->boneVertices.length()) {
                    boneVerts = this->boneVertices[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vertIdx]) != 0)) {
                            this->vertexX[vertIdx] -= SoftwareModel::originX;
                            this->vertexY[vertIdx] -= SoftwareModel::originY;
                            this->vertexZ[vertIdx] -= SoftwareModel::originZ;
                            if (transformZ != 0) {
                                value = MathUtils::sin[transformZ];
                                cosAngle = MathUtils::cos[transformZ];
                                rotA = (this->vertexY[vertIdx] * value + this->vertexX[vertIdx] * cosAngle + 32767) >> 16;
                                this->vertexY[vertIdx] = (this->vertexY[vertIdx] * cosAngle + 32767 - this->vertexX[vertIdx] * value) >> 16;
                                this->vertexX[vertIdx] = rotA;
                            }
                            if (transformX != 0) {
                                value = MathUtils::sin[transformX];
                                cosAngle = MathUtils::cos[transformX];
                                rotA = (this->vertexY[vertIdx] * cosAngle + 32767 - this->vertexZ[vertIdx] * value) >> 16;
                                this->vertexZ[vertIdx] = (this->vertexY[vertIdx] * value + this->vertexZ[vertIdx] * cosAngle + 32767) >> 16;
                                this->vertexY[vertIdx] = rotA;
                            }
                            if (transformY != 0) {
                                value = MathUtils::sin[transformY];
                                cosAngle = MathUtils::cos[transformY];
                                rotA = (this->vertexZ[vertIdx] * value + this->vertexX[vertIdx] * cosAngle + 32767) >> 16;
                                this->vertexZ[vertIdx] = (this->vertexZ[vertIdx] * cosAngle + 32767 - this->vertexX[vertIdx] * value) >> 16;
                                this->vertexX[vertIdx] = rotA;
                            }
                            this->vertexX[vertIdx] += SoftwareModel::originX;
                            this->vertexY[vertIdx] += SoftwareModel::originY;
                            this->vertexZ[vertIdx] += SoftwareModel::originZ;
                        }
                    }
                }
            }
        } else {
            count = matrix[9];
            i = matrix[10];
            label = matrix[11];
            k = matrix[12];
            vertIdx = matrix[13];
            value = matrix[14];
            if (SoftwareModel::originValid) {
                cosAngle = (matrix[0] * SoftwareModel::originX + matrix[3] * SoftwareModel::originY + matrix[6] * SoftwareModel::originZ + 16384) >> 15;
                rotA = (matrix[1] * SoftwareModel::originX + matrix[4] * SoftwareModel::originY + matrix[7] * SoftwareModel::originZ + 16384) >> 15;
                rotB = (matrix[2] * SoftwareModel::originX + matrix[5] * SoftwareModel::originY + matrix[8] * SoftwareModel::originZ + 16384) >> 15;
                cosAngle += k;
                rotA += vertIdx;
                rotB += value;
                SoftwareModel::originX = cosAngle;
                SoftwareModel::originY = rotA;
                SoftwareModel::originZ = rotB;
                SoftwareModel::originValid = false;
            }
            jvm::JArray<jint> rotMatrix = jvm::JArray<jint>(9);
            rotA = MathUtils::cos[transformX] >> 1;
            rotB = MathUtils::sin[transformX] >> 1;
            cosY = MathUtils::cos[transformY] >> 1;
            sinY = MathUtils::sin[transformY] >> 1;
            cosZ = MathUtils::cos[transformZ] >> 1;
            sinZ = MathUtils::sin[transformZ] >> 1;
            sinXcosZ = (rotB * cosZ + 16384) >> 15;
            sinXsinZ = (rotB * sinZ + 16384) >> 15;
            rotMatrix[0] = (cosY * cosZ + sinY * sinXsinZ + 16384) >> 15;
            rotMatrix[1] = (-cosY * sinZ + sinY * sinXcosZ + 16384) >> 15;
            rotMatrix[2] = (sinY * rotA + 16384) >> 15;
            rotMatrix[3] = (rotA * sinZ + 16384) >> 15;
            rotMatrix[4] = (rotA * cosZ + 16384) >> 15;
            rotMatrix[5] = -rotB;
            rotMatrix[6] = (-sinY * cosZ + cosY * sinXsinZ + 16384) >> 15;
            rotMatrix[7] = (sinY * sinZ + cosY * sinXcosZ + 16384) >> 15;
            rotMatrix[8] = (cosY * rotA + 16384) >> 15;
            jint px = (rotMatrix[0] * -SoftwareModel::originX + rotMatrix[1] * -SoftwareModel::originY + rotMatrix[2] * -SoftwareModel::originZ + 16384) >> 15;
            py = (rotMatrix[3] * -SoftwareModel::originX + rotMatrix[4] * -SoftwareModel::originY + rotMatrix[5] * -SoftwareModel::originZ + 16384) >> 15;
            pz = (rotMatrix[6] * -SoftwareModel::originX + rotMatrix[7] * -SoftwareModel::originY + rotMatrix[8] * -SoftwareModel::originZ + 16384) >> 15;
            tx = px + SoftwareModel::originX;
            jint ty = py + SoftwareModel::originY;
            tz = pz + SoftwareModel::originZ;
            jvm::JArray<jint> combinedMatrix = jvm::JArray<jint>(9);
            for (ox = 0; ox < 3; ox++) {
                for (oy = 0; oy < 3; oy++) {
                    oz = 0;
                    for (jint l = 0; l < 3; l++) {
                        oz += rotMatrix[ox * 3 + l] * matrix[oy * 3 + l];
                    }
                    combinedMatrix[ox * 3 + oy] = (oz + 16384) >> 15;
                }
            }
            ox = (rotMatrix[0] * k + rotMatrix[1] * vertIdx + rotMatrix[2] * value + 16384) >> 15;
            oy = (rotMatrix[3] * k + rotMatrix[4] * vertIdx + rotMatrix[5] * value + 16384) >> 15;
            oz = (rotMatrix[6] * k + rotMatrix[7] * vertIdx + rotMatrix[8] * value + 16384) >> 15;
            ox += tx;
            oy += ty;
            oz += tz;
            boneVerts2 = jvm::JArray<jint>(9);
            for (m = 0; m < 3; m++) {
                for (vi = 0; vi < 3; vi++) {
                    rx = 0;
                    for (ry = 0; ry < 3; ry++) {
                        rx += matrix[m * 3 + ry] * combinedMatrix[vi + ry * 3];
                    }
                    boneVerts2[m * 3 + vi] = (rx + 16384) >> 15;
                }
            }
            m = (matrix[0] * ox + matrix[1] * oy + matrix[2] * oz + 16384) >> 15;
            vi = (matrix[3] * ox + matrix[4] * oy + matrix[5] * oz + 16384) >> 15;
            rx = (matrix[6] * ox + matrix[7] * oy + matrix[8] * oz + 16384) >> 15;
            m += count;
            vi += i;
            rx += label;
            for (ry = 0; ry < labelCount; ry++) {
                rz = labels[ry];
                if (rz < this->boneVertices.length()) {
                    jvm::JArray<jint> vertArray = this->boneVertices[rz];
                    for (jint n = 0; n < vertArray.length(); n++) {
                        jint vIdx = vertArray[n];
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vIdx]) != 0)) {
                            jint newX = (boneVerts2[0] * this->vertexX[vIdx] + boneVerts2[1] * this->vertexY[vIdx] + boneVerts2[2] * this->vertexZ[vIdx] + 16384) >> 15;
                            jint newY = (boneVerts2[3] * this->vertexX[vIdx] + boneVerts2[4] * this->vertexY[vIdx] + boneVerts2[5] * this->vertexZ[vIdx] + 16384) >> 15;
                            jint newZ = (boneVerts2[6] * this->vertexX[vIdx] + boneVerts2[7] * this->vertexY[vIdx] + boneVerts2[8] * this->vertexZ[vIdx] + 16384) >> 15;
                            jint finalX = newX + m;
                            jint finalY = newY + vi;
                            jint finalZ = newZ + rx;
                            this->vertexX[vIdx] = finalX;
                            this->vertexY[vIdx] = finalY;
                            this->vertexZ[vIdx] = finalZ;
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
                    boneVerts = this->boneVertices[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vertIdx]) != 0)) {
                            this->vertexX[vertIdx] -= SoftwareModel::originX;
                            this->vertexY[vertIdx] -= SoftwareModel::originY;
                            this->vertexZ[vertIdx] -= SoftwareModel::originZ;
                            this->vertexX[vertIdx] = this->vertexX[vertIdx] * transformX / 128;
                            this->vertexY[vertIdx] = this->vertexY[vertIdx] * transformY / 128;
                            this->vertexZ[vertIdx] = this->vertexZ[vertIdx] * transformZ / 128;
                            this->vertexX[vertIdx] += SoftwareModel::originX;
                            this->vertexY[vertIdx] += SoftwareModel::originY;
                            this->vertexZ[vertIdx] += SoftwareModel::originZ;
                        }
                    }
                }
            }
        } else {
            count = matrix[9];
            i = matrix[10];
            label = matrix[11];
            k = matrix[12];
            vertIdx = matrix[13];
            value = matrix[14];
            if (SoftwareModel::originValid) {
                cosAngle = (matrix[0] * SoftwareModel::originX + matrix[3] * SoftwareModel::originY + matrix[6] * SoftwareModel::originZ + 16384) >> 15;
                rotA = (matrix[1] * SoftwareModel::originX + matrix[4] * SoftwareModel::originY + matrix[7] * SoftwareModel::originZ + 16384) >> 15;
                rotB = (matrix[2] * SoftwareModel::originX + matrix[5] * SoftwareModel::originY + matrix[8] * SoftwareModel::originZ + 16384) >> 15;
                cosAngle += k;
                rotA += vertIdx;
                rotB += value;
                SoftwareModel::originX = cosAngle;
                SoftwareModel::originY = rotA;
                SoftwareModel::originZ = rotB;
                SoftwareModel::originValid = false;
            }
            cosAngle = (transformX << 15) >> 7;
            rotA = (transformY << 15) >> 7;
            rotB = (transformZ << 15) >> 7;
            cosY = (cosAngle * -SoftwareModel::originX + 16384) >> 15;
            sinY = (rotA * -SoftwareModel::originY + 16384) >> 15;
            cosZ = (rotB * -SoftwareModel::originZ + 16384) >> 15;
            sinZ = cosY + SoftwareModel::originX;
            sinXcosZ = sinY + SoftwareModel::originY;
            sinXsinZ = cosZ + SoftwareModel::originZ;
            jvm::JArray<jint> scaleMatrix = jvm::JArray<jint>{(cosAngle * matrix[0] + 16384) >> 15, (cosAngle * matrix[3] + 16384) >> 15, (cosAngle * matrix[6] + 16384) >> 15, (rotA * matrix[1] + 16384) >> 15, (rotA * matrix[4] + 16384) >> 15, (rotA * matrix[7] + 16384) >> 15, (rotB * matrix[2] + 16384) >> 15, (rotB * matrix[5] + 16384) >> 15, (rotB * matrix[8] + 16384) >> 15};
            py = (cosAngle * k + 16384) >> 15;
            pz = (rotA * vertIdx + 16384) >> 15;
            tx = (rotB * value + 16384) >> 15;
            jint offX = py + sinZ;
            jint offY = pz + sinXcosZ;
            jint offZ = tx + sinXsinZ;
            jvm::JArray<jint> resultMatrix = jvm::JArray<jint>(9);
            jint m2 = 0;
            for (tz = 0; tz < 3; tz++) {
                for (m2 = 0; m2 < 3; m2++) {
                    ox = 0;
                    for (oy = 0; oy < 3; oy++) {
                        ox += matrix[tz * 3 + oy] * scaleMatrix[m2 + oy * 3];
                    }
                    resultMatrix[tz * 3 + m2] = (ox + 16384) >> 15;
                }
            }
            tz = (matrix[0] * offX + matrix[1] * offY + matrix[2] * offZ + 16384) >> 15;
            m2 = (matrix[3] * offX + matrix[4] * offY + matrix[5] * offZ + 16384) >> 15;
            ox = (matrix[6] * offX + matrix[7] * offY + matrix[8] * offZ + 16384) >> 15;
            tz += count;
            m2 += i;
            ox += label;
            for (oy = 0; oy < labelCount; oy++) {
                oz = labels[oy];
                if (oz < this->boneVertices.length()) {
                    boneVerts2 = this->boneVertices[oz];
                    for (m = 0; m < boneVerts2.length(); m++) {
                        vi = boneVerts2[m];
                        if ((this->vertexSources == nullptr) || ((mask & this->vertexSources[vi]) != 0)) {
                            rx = (resultMatrix[0] * this->vertexX[vi] + resultMatrix[1] * this->vertexY[vi] + resultMatrix[2] * this->vertexZ[vi] + 16384) >> 15;
                            ry = (resultMatrix[3] * this->vertexX[vi] + resultMatrix[4] * this->vertexY[vi] + resultMatrix[5] * this->vertexZ[vi] + 16384) >> 15;
                            rz = (resultMatrix[6] * this->vertexX[vi] + resultMatrix[7] * this->vertexY[vi] + resultMatrix[8] * this->vertexZ[vi] + 16384) >> 15;
                            jint outX = rx + tz;
                            jint outY = ry + m2;
                            jint outZ = rz + ox;
                            this->vertexX[vi] = outX;
                            this->vertexY[vi] = outY;
                            this->vertexZ[vi] = outZ;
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
                    boneVerts = this->boneTriangles[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        if ((this->triangleSources == nullptr) || ((mask & this->triangleSources[vertIdx]) != 0)) {
                            value = (this->triangleAlpha[vertIdx] & 0xFF) + transformX * 8;
                            if (value < 0) {
                                value = 0;
                            } else if (value > 255) {
                                value = 255;
                            }
                            this->triangleAlpha[vertIdx] = (jbyte)value;
                        }
                    }
                }
            }
        }
    } else if (transformType == 7 && this->boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < this->boneTriangles.length()) {
                boneVerts = this->boneTriangles[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    if ((this->triangleSources == nullptr) || ((mask & this->triangleSources[vertIdx]) != 0)) {
                        value = this->triangleColors[vertIdx] & 0xFFFF;
                        cosAngle = (value >> 10) & 0x3F;
                        rotA = (value >> 7) & 0x7;
                        rotB = value & 0x7F;
                        jint newHue = (cosAngle + transformX) & 0x3F;
                        rotA += transformY;
                        if (rotA < 0) {
                            rotA = 0;
                        } else if (rotA > 7) {
                            rotA = 7;
                        }
                        rotB += transformZ;
                        if (rotB < 0) {
                            rotB = 0;
                        } else if (rotB > 127) {
                            rotB = 127;
                        }
                        this->triangleColors[vertIdx] = (jshort)((newHue << 10) | (rotA << 7) | rotB);
                    }
                }
                this->colorsModified = true;
            }
        }
    }
}

// client!w.a (IIII)V
void SoftwareModel::transformShadowBone(jint transformType, jint transformX, jint transformY, jint transformZ) {
    jint i = 0;
    jint sinAngle = 0;
    if (transformType == 0) {
        i = 0;
        SoftwareModel::originX = 0;
        SoftwareModel::originY = 0;
        SoftwareModel::originZ = 0;
        for (sinAngle = 0; sinAngle < this->vertexCount; sinAngle++) {
            SoftwareModel::originX += this->vertexX[sinAngle];
            SoftwareModel::originY += this->vertexY[sinAngle];
            SoftwareModel::originZ += this->vertexZ[sinAngle];
            i++;
        }
        if (i > 0) {
            SoftwareModel::originX = jvm::idiv(SoftwareModel::originX, i) + transformX;
            SoftwareModel::originY = jvm::idiv(SoftwareModel::originY, i) + transformY;
            SoftwareModel::originZ = jvm::idiv(SoftwareModel::originZ, i) + transformZ;
        } else {
            SoftwareModel::originX = transformX;
            SoftwareModel::originY = transformY;
            SoftwareModel::originZ = transformZ;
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
                this->vertexX[i] -= SoftwareModel::originX;
                this->vertexY[i] -= SoftwareModel::originY;
                this->vertexZ[i] -= SoftwareModel::originZ;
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
                this->vertexX[i] += SoftwareModel::originX;
                this->vertexY[i] += SoftwareModel::originY;
                this->vertexZ[i] += SoftwareModel::originZ;
            }
        } else if (transformType == 3) {
            for (i = 0; i < this->vertexCount; i++) {
                this->vertexX[i] -= SoftwareModel::originX;
                this->vertexY[i] -= SoftwareModel::originY;
                this->vertexZ[i] -= SoftwareModel::originZ;
                this->vertexX[i] = this->vertexX[i] * transformX / 128;
                this->vertexY[i] = this->vertexY[i] * transformY / 128;
                this->vertexZ[i] = this->vertexZ[i] * transformZ / 128;
                this->vertexX[i] += SoftwareModel::originX;
                this->vertexY[i] += SoftwareModel::originY;
                this->vertexZ[i] += SoftwareModel::originZ;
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
        } else if (transformType == 7) {
            for (i = 0; i < this->triangleCount; i++) {
                sinAngle = this->triangleColors[i] & 0xFFFF;
                cosAngle = (sinAngle >> 10) & 0x3F;
                temp = (sinAngle >> 7) & 0x7;
                jint lightness = sinAngle & 0x7F;
                jint newHue = (cosAngle + transformX) & 0x3F;
                temp += transformY;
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
            this->colorsModified = true;
        }
    }
}

// client!w.c (III)V
void SoftwareModel::translate(jint dx, jint dy, jint dz) {
    for (jint i = 0; i < this->vertexCount; i++) {
        this->vertexX[i] += dx;
        this->vertexY[i] += dy;
        this->vertexZ[i] += dz;
    }
    this->boundsValid = false;
}

// client!w.b (ZZZ)Lclient!ak;
jvm::Ref<Model> SoftwareModel::copyForLoc(jboolean shareAlpha, jboolean shareColors, jboolean shareNormals) {
    if (!shareAlpha && SoftwareModel::locCopyAlpha.length() < this->triangleCount) {
        SoftwareModel::locCopyAlpha = jvm::JArray<jbyte>(this->triangleCount + 100);
    }
    if (!shareColors && SoftwareModel::locCopyColors.length() < this->triangleCount) {
        SoftwareModel::locCopyFaceColorA = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::locCopyFaceColorB = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::locCopyFaceColorC = jvm::JArray<jint>(this->triangleCount + 100);
        SoftwareModel::locCopyColors = jvm::JArray<jshort>(this->triangleCount + 100);
    }
    return this->copy(shareAlpha, shareColors, SoftwareModel::locCopyTarget, SoftwareModel::locCopyAlpha, SoftwareModel::locCopyColors, SoftwareModel::locCopyFaceColorA, SoftwareModel::locCopyFaceColorB, SoftwareModel::locCopyFaceColorC);
}

// static initializers, in Java's textual order
void SoftwareModel::clinit() {
    locCopyTarget = jvm::jnew<SoftwareModel>();
    entityCopyTarget = jvm::jnew<SoftwareModel>();
    animCopyTarget = jvm::jnew<SoftwareModel>();
    projectTriangle = jvm::JArray<jboolean>(4096);
    priorityTriangleCounts = jvm::JArray<jint>(12);
    clippedScreenX = jvm::JArray<jint>(10);
    vertexDepth = jvm::JArray<jint>(4096);
    projectSceneZ = jvm::JArray<jint>(4096);
    normalTrianglePriority = jvm::JArray<jint>(4096);
    clippedScreenY = jvm::JArray<jint>(10);
    projectSceneY = jvm::JArray<jint>(4096);
    vertexScreenY = jvm::JArray<jint>(4096);
    clippedLightness = jvm::JArray<jint>(10);
    testTriangleX = jvm::JArray<jboolean>(4096);
    priorityTriangles = jvm::newArray2D<jint>(12, 4096);
    highTrianglePriority = jvm::JArray<jint>(4096);
    vertexScreenX = jvm::JArray<jint>(4096);
    lowTrianglePriority = jvm::JArray<jint>(12);
    projectSceneX = jvm::JArray<jint>(4096);
    deferredTriangles = jvm::JArray<jint>(8192);
    locCopyFaceColorA = jvm::JArray<jint>(1);
    locCopyColors = jvm::JArray<jshort>(1);
    locCopyAlpha = jvm::JArray<jbyte>(1);
    locCopyFaceColorB = jvm::JArray<jint>(1);
    locCopyFaceColorC = jvm::JArray<jint>(1);
    entityCopyFaceColorC = jvm::JArray<jint>(1);
    entityCopyFaceColorA = jvm::JArray<jint>(1);
    entityCopyAlpha = jvm::JArray<jbyte>(1);
    entityCopyFaceColorB = jvm::JArray<jint>(1);
    entityCopyColors = jvm::JArray<jshort>(1);
    animCopyFaceColorC = jvm::JArray<jint>(1);
    animCopyColors = jvm::JArray<jshort>(1);
    animCopyFaceColorA = jvm::JArray<jint>(1);
    animCopyAlpha = jvm::JArray<jbyte>(1);
    animCopyFaceColorB = jvm::JArray<jint>(1);
    {
        if (SoftwareModel::useDepthSort) {
            SoftwareModel::triangleDepths = jvm::JArray<jint>(4096);
            SoftwareModel::depthTriangles = jvm::JArray<jint>(4096);
        } else {
            SoftwareModel::bucketCounts = jvm::JArray<jint>(1600);
            SoftwareModel::bucketTriangles = jvm::newArray2D<jint>(1600, 64);
            SoftwareModel::overflowBucketCounts = jvm::JArray<jint>(32);
            SoftwareModel::overflowBucketTriangles = jvm::newArray2D<jint>(32, 512);
        }
    }
}


} // namespace rt4
