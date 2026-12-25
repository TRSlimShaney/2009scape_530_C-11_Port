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

jvm::Ref<SoftwareModel> SoftwareModel::locCopyTarget;
jvm::Ref<SoftwareModel> SoftwareModel::entityCopyTarget;
jvm::Ref<SoftwareModel> SoftwareModel::animCopyTarget;
jvm::JArray<bool> SoftwareModel::projectTriangle;
jvm::JArray<int> SoftwareModel::priorityTriangleCounts;
jvm::JArray<int> SoftwareModel::clippedScreenX;
jvm::JArray<int> SoftwareModel::vertexDepth;
jvm::JArray<int> SoftwareModel::projectSceneZ;
jvm::JArray<int> SoftwareModel::normalTrianglePriority;
jvm::JArray<int> SoftwareModel::clippedScreenY;
jvm::JArray<int> SoftwareModel::projectSceneY;
jvm::JArray<int> SoftwareModel::vertexScreenY;
jvm::JArray<int> SoftwareModel::clippedLightness;
jvm::JArray<bool> SoftwareModel::testTriangleX;
jvm::JArray<jvm::JArray<int> > SoftwareModel::priorityTriangles;
jvm::JArray<int> SoftwareModel::highTrianglePriority;
jvm::JArray<int> SoftwareModel::vertexScreenX;
jvm::JArray<int> SoftwareModel::lowTrianglePriority;
jvm::JArray<int> SoftwareModel::projectSceneX;
jvm::JArray<int> SoftwareModel::deferredTriangles;
jvm::JArray<jvm::JArray<int> > SoftwareModel::overflowBucketTriangles;
bool SoftwareModel::useDepthSort = false;
jvm::JArray<int> SoftwareModel::locCopyFaceColorA;
jvm::JArray<int16_t> SoftwareModel::locCopyColors;
jvm::JArray<int8_t> SoftwareModel::locCopyAlpha;
jvm::JArray<int> SoftwareModel::locCopyFaceColorB;
jvm::JArray<int> SoftwareModel::locCopyFaceColorC;
int SoftwareModel::originZ;
int SoftwareModel::originY;
int SoftwareModel::originX;
jvm::JArray<int> SoftwareModel::triangleDepths;
jvm::JArray<int> SoftwareModel::depthTriangles;
jvm::JArray<jvm::JArray<int> > SoftwareModel::bucketTriangles;
jvm::JArray<int> SoftwareModel::bucketCounts;
jvm::JArray<int> SoftwareModel::overflowBucketCounts;
jvm::JArray<int> SoftwareModel::entityCopyFaceColorC;
jvm::JArray<int> SoftwareModel::entityCopyFaceColorA;
jvm::JArray<int8_t> SoftwareModel::entityCopyAlpha;
jvm::JArray<int> SoftwareModel::entityCopyFaceColorB;
jvm::JArray<int16_t> SoftwareModel::entityCopyColors;
jvm::JArray<int> SoftwareModel::animCopyFaceColorC;
jvm::JArray<int16_t> SoftwareModel::animCopyColors;
jvm::JArray<int> SoftwareModel::animCopyFaceColorA;
jvm::JArray<int8_t> SoftwareModel::animCopyAlpha;
jvm::JArray<int> SoftwareModel::animCopyFaceColorB;
bool SoftwareModel::originValid = false;
int SoftwareModel::overflowBucketCount = 0;

SoftwareModel::SoftwareModel() {
}

SoftwareModel::SoftwareModel(jvm::Ref<RawModel> model, int ambience, int contrast, int lightX, int lightY, int lightZ) {
    model->calculateNormals();
    model->createBones();
    vertexCount = model->vertexCount;
    vertexX = model->vertexX;
    vertexY = model->vertexY;
    vertexZ = model->vertexZ;
    triangleCount = model->triangleCount;
    triangleVertexA = model->triangleVertexA;
    triangleVertexB = model->triangleVertexB;
    triangleVertexC = model->triangleVertexC;
    trianglePriorities = model->trianglePriorities;
    triangleAlpha = model->triangleAlpha;
    priority = model->priority;
    triangleColors = model->triangleColors;
    boneVertices = model->boneVertices;
    boneTriangles = model->boneTriangles;
    triangleSources = model->triangleSources;
    vertexSources = model->vertexSources;
    int lightMagnitude = jvm::d2i(std::sqrt((double)(lightX * lightX + lightY * lightY + lightZ * lightZ)));
    int contrastLight = (contrast * lightMagnitude) >> 8;
    faceColorA = jvm::JArray<int>(triangleCount);
    faceColorB = jvm::JArray<int>(triangleCount);
    triangleInfo = jvm::JArray<int>(triangleCount);
    int i = 0;
    if (model->triangleTextures == nullptr) {
        triangleTextures = nullptr;
    } else {
        triangleTextures = jvm::JArray<int16_t>(triangleCount);
        for (i = 0; i < triangleCount; i++) {
            int16_t texture = model->triangleTextures[i];
            if (texture != -1 && Rasteriser::textureProvider->isTextureRepeating((int)texture)) {
                triangleTextures[i] = texture;
            } else {
                triangleTextures[i] = (int16_t)-1;
            }
        }
    }
    if (model->texturedCount > 0 && model->triangleTextureIndex != nullptr) {
        jvm::JArray<int> texRefCounts = jvm::JArray<int>(model->texturedCount);
        int texIdx = 0;
        for (texIdx = 0; texIdx < triangleCount; texIdx++) {
            if (model->triangleTextureIndex[texIdx] != -1) {
                texRefCounts[model->triangleTextureIndex[texIdx] & 0xFF]++;
            }
        }
        texturedFaceCount = 0;
        for (texIdx = 0; texIdx < model->texturedCount; texIdx++) {
            if (texRefCounts[texIdx] > 0 && model->textureTypes[texIdx] == 0) {
                texturedFaceCount++;
            }
        }
        textureFacesP = jvm::JArray<int>(texturedFaceCount);
        textureFacesM = jvm::JArray<int>(texturedFaceCount);
        textureFacesN = jvm::JArray<int>(texturedFaceCount);
        texIdx = 0;
        int j = 0;
        for (j = 0; j < model->texturedCount; j++) {
            if (texRefCounts[j] > 0 && model->textureTypes[j] == 0) {
                textureFacesP[texIdx] = model->textureFacesP[j] & 0xFFFF;
                textureFacesM[texIdx] = model->textureFacesM[j] & 0xFFFF;
                textureFacesN[texIdx] = model->textureFacesN[j] & 0xFFFF;
                texRefCounts[j] = texIdx++;
            } else {
                texRefCounts[j] = -1;
            }
        }
        triangleTextureIndex = jvm::JArray<int8_t>(triangleCount);
        for (j = 0; j < triangleCount; j++) {
            if (model->triangleTextureIndex[j] == -1) {
                triangleTextureIndex[j] = (int8_t)-1;
            } else {
                triangleTextureIndex[j] = (int8_t)texRefCounts[model->triangleTextureIndex[j] & 0xFF];
                if (triangleTextureIndex[j] == -1 && triangleTextures != nullptr) {
                    triangleTextures[j] = (int16_t)-1;
                }
            }
        }
    }
    for (i = 0; i < triangleCount; i++) {
        int8_t renderType = 0;
        if (model->triangleInfo == nullptr) {
            renderType = (int8_t)0;
        } else {
            renderType = model->triangleInfo[i];
        }
        int8_t alpha = 0;
        if (model->triangleAlpha == nullptr) {
            alpha = (int8_t)0;
        } else {
            alpha = model->triangleAlpha[i];
        }
        int16_t textureId = 0;
        if (triangleTextures == nullptr) {
            textureId = (int16_t)-1;
        } else {
            textureId = triangleTextures[i];
        }
        if (alpha == -2) {
            renderType = (int8_t)3;
        }
        if (alpha == -1) {
            renderType = (int8_t)2;
        }
        jvm::Ref<VertexNormal> normal;
        int lightness = 0;
        jvm::Ref<TriangleNormal> faceNormal;
        if (textureId == -1) {
            if (renderType == 0) {
                int color = model->triangleColors[i] & 0xFFFF;
                if ((model->mergedNormals == nullptr) || (model->mergedNormals[triangleVertexA[i]] == nullptr)) {
                    normal = model->vertexNormals[triangleVertexA[i]];
                } else {
                    normal = model->mergedNormals[triangleVertexA[i]];
                }
                lightness = (ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude))) << 17;
                faceColorA[i] = lightness | ColorUtils::multiplyLightness2(color, lightness >> 17);
                if ((model->mergedNormals == nullptr) || (model->mergedNormals[triangleVertexB[i]] == nullptr)) {
                    normal = model->vertexNormals[triangleVertexB[i]];
                } else {
                    normal = model->mergedNormals[triangleVertexB[i]];
                }
                lightness = (ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude))) << 17;
                faceColorB[i] = lightness | ColorUtils::multiplyLightness2(color, lightness >> 17);
                if ((model->mergedNormals == nullptr) || (model->mergedNormals[triangleVertexC[i]] == nullptr)) {
                    normal = model->vertexNormals[triangleVertexC[i]];
                } else {
                    normal = model->mergedNormals[triangleVertexC[i]];
                }
                lightness = (ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude))) << 17;
                triangleInfo[i] = lightness | ColorUtils::multiplyLightness2(color, lightness >> 17);
            } else if (renderType == 1) {
                faceNormal = model->triangleNormals[i];
                lightness = (ambience + jvm::idiv((lightX * faceNormal->x + lightY * faceNormal->y + lightZ * faceNormal->z), (contrastLight + contrastLight / 2))) << 17;
                faceColorA[i] = lightness | ColorUtils::multiplyLightness2(model->triangleColors[i] & 0xFFFF, lightness >> 17);
                triangleInfo[i] = -1;
            } else if (renderType == 3) {
                faceColorA[i] = 128;
                triangleInfo[i] = -1;
            } else {
                triangleInfo[i] = -2;
            }
        } else if (renderType == 0) {
            if ((model->mergedNormals == nullptr) || (model->mergedNormals[triangleVertexA[i]] == nullptr)) {
                normal = model->vertexNormals[triangleVertexA[i]];
            } else {
                normal = model->mergedNormals[triangleVertexA[i]];
            }
            lightness = ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude));
            faceColorA[i] = ColorUtils::clampLightness(lightness);
            if ((model->mergedNormals == nullptr) || (model->mergedNormals[triangleVertexB[i]] == nullptr)) {
                normal = model->vertexNormals[triangleVertexB[i]];
            } else {
                normal = model->mergedNormals[triangleVertexB[i]];
            }
            lightness = ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude));
            faceColorB[i] = ColorUtils::clampLightness(lightness);
            if ((model->mergedNormals == nullptr) || (model->mergedNormals[triangleVertexC[i]] == nullptr)) {
                normal = model->vertexNormals[triangleVertexC[i]];
            } else {
                normal = model->mergedNormals[triangleVertexC[i]];
            }
            lightness = ambience + jvm::idiv((lightX * normal->x + lightY * normal->y + lightZ * normal->z), (contrastLight * normal->magnitude));
            triangleInfo[i] = ColorUtils::clampLightness(lightness);
        } else if (renderType == 1) {
            faceNormal = model->triangleNormals[i];
            lightness = ambience + jvm::idiv((lightX * faceNormal->x + lightY * faceNormal->y + lightZ * faceNormal->z), (contrastLight + contrastLight / 2));
            faceColorA[i] = ColorUtils::clampLightness(lightness);
            triangleInfo[i] = -1;
        } else {
            triangleInfo[i] = -2;
        }
    }
}

SoftwareModel::SoftwareModel(jvm::JArray<jvm::Ref<SoftwareModel> > models, int count) {
    bool hasPriorities = false;
    bool hasAlpha = false;
    bool hasTextures = false;
    bool hasTextureIndex = false;
    vertexCount = 0;
    triangleCount = 0;
    texturedFaceCount = 0;
    priority = (int8_t)-1;
    int i = 0;
    jvm::Ref<SoftwareModel> subModel;
    for (i = 0; i < count; i++) {
        subModel = models[i];
        if (subModel != nullptr) {
            vertexCount += subModel->vertexCount;
            triangleCount += subModel->triangleCount;
            texturedFaceCount += subModel->texturedFaceCount;
            if (subModel->trianglePriorities == nullptr) {
                if (priority == -1) {
                    priority = subModel->priority;
                }
                if (priority != subModel->priority) {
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
    vertexX = jvm::JArray<int>(vertexCount);
    vertexY = jvm::JArray<int>(vertexCount);
    vertexZ = jvm::JArray<int>(vertexCount);
    triangleVertexA = jvm::JArray<int>(triangleCount);
    triangleVertexB = jvm::JArray<int>(triangleCount);
    triangleVertexC = jvm::JArray<int>(triangleCount);
    faceColorA = jvm::JArray<int>(triangleCount);
    faceColorB = jvm::JArray<int>(triangleCount);
    triangleInfo = jvm::JArray<int>(triangleCount);
    if (hasPriorities) {
        trianglePriorities = jvm::JArray<int8_t>(triangleCount);
    }
    if (hasAlpha) {
        triangleAlpha = jvm::JArray<int8_t>(triangleCount);
    }
    if (hasTextures) {
        triangleTextures = jvm::JArray<int16_t>(triangleCount);
    }
    if (hasTextureIndex) {
        triangleTextureIndex = jvm::JArray<int8_t>(triangleCount);
    }
    if (texturedFaceCount > 0) {
        textureFacesP = jvm::JArray<int>(texturedFaceCount);
        textureFacesM = jvm::JArray<int>(texturedFaceCount);
        textureFacesN = jvm::JArray<int>(texturedFaceCount);
    }
    triangleColors = jvm::JArray<int16_t>(triangleCount);
    vertexCount = 0;
    triangleCount = 0;
    texturedFaceCount = 0;
    for (i = 0; i < count; i++) {
        subModel = models[i];
        if (subModel != nullptr) {
            int j = 0;
            for (j = 0; j < subModel->triangleCount; j++) {
                triangleVertexA[triangleCount] = subModel->triangleVertexA[j] + vertexCount;
                triangleVertexB[triangleCount] = subModel->triangleVertexB[j] + vertexCount;
                triangleVertexC[triangleCount] = subModel->triangleVertexC[j] + vertexCount;
                faceColorA[triangleCount] = subModel->faceColorA[j];
                faceColorB[triangleCount] = subModel->faceColorB[j];
                triangleInfo[triangleCount] = subModel->triangleInfo[j];
                triangleColors[triangleCount] = subModel->triangleColors[j];
                if (hasPriorities) {
                    if (subModel->trianglePriorities == nullptr) {
                        trianglePriorities[triangleCount] = subModel->priority;
                    } else {
                        trianglePriorities[triangleCount] = subModel->trianglePriorities[j];
                    }
                }
                if (hasAlpha && subModel->triangleAlpha != nullptr) {
                    triangleAlpha[triangleCount] = subModel->triangleAlpha[j];
                }
                if (hasTextures) {
                    if (subModel->triangleTextures == nullptr) {
                        triangleTextures[triangleCount] = (int16_t)-1;
                    } else {
                        triangleTextures[triangleCount] = subModel->triangleTextures[j];
                    }
                }
                if (hasTextureIndex) {
                    if ((subModel->triangleTextureIndex == nullptr) || (subModel->triangleTextureIndex[j] == -1)) {
                        triangleTextureIndex[triangleCount] = (int8_t)-1;
                    } else {
                        triangleTextureIndex[triangleCount] = (int8_t)(subModel->triangleTextureIndex[j] + texturedFaceCount);
                    }
                }
                triangleCount++;
            }
            for (j = 0; j < subModel->texturedFaceCount; j++) {
                textureFacesP[texturedFaceCount] = subModel->textureFacesP[j] + vertexCount;
                textureFacesM[texturedFaceCount] = subModel->textureFacesM[j] + vertexCount;
                textureFacesN[texturedFaceCount] = subModel->textureFacesN[j] + vertexCount;
                texturedFaceCount++;
            }
            for (j = 0; j < subModel->vertexCount; j++) {
                vertexX[vertexCount] = subModel->vertexX[j];
                vertexY[vertexCount] = subModel->vertexY[j];
                vertexZ[vertexCount] = subModel->vertexZ[j];
                vertexCount++;
            }
        }
    }
}

SoftwareModel::~SoftwareModel() {
}

void SoftwareModel::enableDepthSortMode() {
    useDepthSort = true;
    triangleDepths = jvm::JArray<int>(4096);
    depthTriangles = jvm::JArray<int>(4096);
    bucketCounts = nullptr;
    bucketTriangles = nullptr;
    overflowBucketCounts = nullptr;
    overflowBucketTriangles = nullptr;
}

void SoftwareModel::enableBucketSortMode() {
    useDepthSort = false;
    triangleDepths = nullptr;
    depthTriangles = nullptr;
    bucketCounts = jvm::JArray<int>(1600);
    bucketTriangles = jvm::newArray2D<int>(1600, 64);
    overflowBucketCounts = jvm::JArray<int>(32);
    overflowBucketTriangles = jvm::newArray2D<int>(32, 512);
}

void SoftwareModel::drawTriangle(int index) {
    if (projectTriangle[index]) {
        drawProjectedTriangle(index);
        return;
    }
    int a = triangleVertexA[index];
    int b = triangleVertexB[index];
    int c = triangleVertexC[index];
    Rasteriser::testX = testTriangleX[index];
    if (triangleAlpha == nullptr) {
        Rasteriser::alpha = 0;
    } else {
        Rasteriser::alpha = triangleAlpha[index] & 0xFF;
    }
    if (triangleTextures != nullptr && triangleTextures[index] != -1) {
        int tA = 0;
        int tB = 0;
        int tC = 0;
        if ((triangleTextureIndex == nullptr) || (triangleTextureIndex[index] == -1)) {
            tA = a;
            tB = b;
            tC = c;
        } else {
            int texIdx = triangleTextureIndex[index] & 0xFF;
            tA = textureFacesP[texIdx];
            tB = textureFacesM[texIdx];
            tC = textureFacesN[texIdx];
        }
        if (triangleInfo[index] == -1) {
            Rasteriser::fillTexturedAlphaTriangle(vertexScreenY[a], vertexScreenY[b], vertexScreenY[c], vertexScreenX[a], vertexScreenX[b], vertexScreenX[c], faceColorA[index], faceColorA[index], faceColorA[index], projectSceneX[tA], projectSceneX[tB], projectSceneX[tC], projectSceneY[tA], projectSceneY[tB], projectSceneY[tC], projectSceneZ[tA], projectSceneZ[tB], projectSceneZ[tC], (int)triangleTextures[index]);
        } else {
            Rasteriser::fillTexturedAlphaTriangle(vertexScreenY[a], vertexScreenY[b], vertexScreenY[c], vertexScreenX[a], vertexScreenX[b], vertexScreenX[c], faceColorA[index], faceColorB[index], triangleInfo[index], projectSceneX[tA], projectSceneX[tB], projectSceneX[tC], projectSceneY[tA], projectSceneY[tB], projectSceneY[tC], projectSceneZ[tA], projectSceneZ[tB], projectSceneZ[tC], (int)triangleTextures[index]);
        }
    } else if (triangleInfo[index] == -1) {
        Rasteriser::fillTriangle(vertexScreenY[a], vertexScreenY[b], vertexScreenY[c], vertexScreenX[a], vertexScreenX[b], vertexScreenX[c], Rasteriser::palette[faceColorA[index] & 0xFFFF]);
    } else {
        Rasteriser::fillGouraudTriangle(vertexScreenY[a], vertexScreenY[b], vertexScreenY[c], vertexScreenX[a], vertexScreenX[b], vertexScreenX[c], faceColorA[index] & 0xFFFF, faceColorB[index] & 0xFFFF, triangleInfo[index] & 0xFFFF);
    }
}

void SoftwareModel::rotate180() {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] = -vertexX[i];
        vertexZ[i] = -vertexZ[i];
    }
    boundsValid = false;
}

void SoftwareModel::recalculateTriangleColors() {
    for (int i = 0; i < triangleCount; i++) {
        int16_t texture = triangleTextures == nullptr ? (int16_t)-1 : triangleTextures[i];
        if (texture == -1) {
            int color = triangleColors[i] & 0xFFFF;
            int packed = 0;
            if (triangleInfo[i] == -1) {
                packed = faceColorA[i] & -131072;
                faceColorA[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
            } else if (triangleInfo[i] != -2) {
                packed = faceColorA[i] & -131072;
                faceColorA[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
                packed = faceColorB[i] & -131072;
                faceColorB[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
                packed = triangleInfo[i] & -131072;
                triangleInfo[i] = packed | ColorUtils::multiplyLightness2(color, packed >> 17);
            }
        }
    }
}

int SoftwareModel::getMinZ() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)minZ;
}

int SoftwareModel::getMinY() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)minY;
}

jvm::Ref<Model> SoftwareModel::copy(bool shareAlpha, bool shareColors, jvm::Ref<SoftwareModel> model, jvm::JArray<int8_t> alphaBuffer, jvm::JArray<int16_t> colorsBuffer, jvm::JArray<int> faceColorABuffer, jvm::JArray<int> faceColorBBuffer, jvm::JArray<int> infoBuffer) {
    model->vertexCount = vertexCount;
    model->triangleCount = triangleCount;
    model->texturedFaceCount = texturedFaceCount;
    if ((model->vertexX == nullptr) || (model->vertexX.length() < vertexCount)) {
        model->vertexX = jvm::JArray<int>(vertexCount + 100);
        model->vertexY = jvm::JArray<int>(vertexCount + 100);
        model->vertexZ = jvm::JArray<int>(vertexCount + 100);
    }
    int i = 0;
    for (i = 0; i < vertexCount; i++) {
        model->vertexX[i] = vertexX[i];
        model->vertexY[i] = vertexY[i];
        model->vertexZ[i] = vertexZ[i];
    }
    if (shareAlpha) {
        model->triangleAlpha = triangleAlpha;
    } else {
        model->triangleAlpha = alphaBuffer;
        if (triangleAlpha == nullptr) {
            for (i = 0; i < triangleCount; i++) {
                model->triangleAlpha[i] = (int8_t)0;
            }
        } else {
            for (i = 0; i < triangleCount; i++) {
                model->triangleAlpha[i] = triangleAlpha[i];
            }
        }
    }
    if (shareColors) {
        model->triangleColors = triangleColors;
        model->faceColorA = faceColorA;
        model->faceColorB = faceColorB;
        model->triangleInfo = triangleInfo;
    } else {
        model->triangleColors = colorsBuffer;
        model->faceColorA = faceColorABuffer;
        model->faceColorB = faceColorBBuffer;
        model->triangleInfo = infoBuffer;
        for (i = 0; i < triangleCount; i++) {
            model->triangleColors[i] = triangleColors[i];
            model->faceColorA[i] = faceColorA[i];
            model->faceColorB[i] = faceColorB[i];
            model->triangleInfo[i] = triangleInfo[i];
        }
    }
    model->triangleVertexA = triangleVertexA;
    model->triangleVertexB = triangleVertexB;
    model->triangleVertexC = triangleVertexC;
    model->trianglePriorities = trianglePriorities;
    model->triangleTextureIndex = triangleTextureIndex;
    model->triangleTextures = triangleTextures;
    model->priority = priority;
    model->textureFacesP = textureFacesP;
    model->textureFacesM = textureFacesM;
    model->textureFacesN = textureFacesN;
    model->boneVertices = boneVertices;
    model->boneTriangles = boneTriangles;
    model->vertexSources = vertexSources;
    model->triangleSources = triangleSources;
    model->pickable = pickable;
    model->boundsValid = false;
    return model;
}

void SoftwareModel::rotateX(int angle) {
    int sinAngle = MathUtils::sin[angle];
    int cosAngle = MathUtils::cos[angle];
    for (int i = 0; i < vertexCount; i++) {
        int newY = (vertexY[i] * cosAngle - vertexZ[i] * sinAngle) >> 16;
        vertexZ[i] = (vertexY[i] * sinAngle + vertexZ[i] * cosAngle) >> 16;
        vertexY[i] = newY;
    }
    boundsValid = false;
}

bool SoftwareModel::hasAnimationBones() {
    if (boneVertices == nullptr) {
        return false;
    } else {
        originX = 0;
        originY = 0;
        originZ = 0;
        return true;
    }
}

void SoftwareModel::rotateZ(int angle) {
    int sinAngle = MathUtils::sin[angle];
    int cosAngle = MathUtils::cos[angle];
    for (int i = 0; i < vertexCount; i++) {
        int newX = (vertexY[i] * sinAngle + vertexX[i] * cosAngle) >> 16;
        vertexY[i] = (vertexY[i] * cosAngle - vertexX[i] * sinAngle) >> 16;
        vertexX[i] = newX;
    }
    boundsValid = false;
}

void SoftwareModel::render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane, jvm::Ref<ParticleSystem> particleSystem) {
    if (!boundsValid) {
        calculateBounds();
    }
    int a = (sceneY * cosCameraYaw - sceneX * sinCameraYaw) >> 16;
    int b = (sceneZ * sinCameraPitch + a * cosCameraPitch) >> 16;
    int c = b + ((lengthXZ * cosCameraPitch + maxY * sinCameraPitch) >> 16);
    int d = b + ((-lengthXZ * cosCameraPitch + minY * sinCameraPitch) >> 16);
    if ((c <= 50) || (d >= 3500)) {
        return;
    }
    int e = (sceneY * sinCameraYaw + sceneX * cosCameraYaw) >> 16;
    int minScreenX = (e + lengthXZ) << 9;
    if (jvm::idiv(minScreenX, c) <= Rasteriser::screenLowerX) {
        return;
    }
    int maxScreenX = (e - lengthXZ) << 9;
    if (jvm::idiv(maxScreenX, c) >= Rasteriser::screenUpperX) {
        return;
    }
    int f = (sceneZ * cosCameraPitch - a * sinCameraPitch) >> 16;
    int minScreenY = (f + ((lengthXZ * sinCameraPitch + maxY * cosCameraPitch) >> 16)) << 9;
    if (jvm::idiv(minScreenY, c) <= Rasteriser::screenLowerY) {
        return;
    }
    int maxScreenY = (f + ((-lengthXZ * sinCameraPitch + minY * cosCameraPitch) >> 16)) << 9;
    if (jvm::idiv(maxScreenY, c) >= Rasteriser::screenUpperY) {
        return;
    }
    bool project1 = false;
    bool project2 = d <= 50;
    bool project = project2 || (texturedFaceCount > 0);
    int cx = Rasteriser::centerX;
    int cy = Rasteriser::centerY;
    int yawsin = 0;
    int yawcos = 0;
    if (yaw != 0) {
        yawsin = MathUtils::sin[yaw];
        yawcos = MathUtils::cos[yaw];
    }
    bool needsPicking = false;
    int v = 0;
    int x = 0;
    int y = 0;
    int z = 0;
    bool roofVisibilityLocPick = false;
    bool miniMenuPick = key > INT64_C(0);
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
            jvm::JArray<int> cornersX = jvm::JArray<int>{(int)minX, (int)maxX, (int)minX, (int)maxX, (int)minX, (int)maxX, (int)minX, (int)maxX};
            jvm::JArray<int> cornersZ = jvm::JArray<int>{(int)minZ, (int)minZ, (int)maxZ, (int)maxZ, (int)minZ, (int)minZ, (int)maxZ, (int)maxZ};
            jvm::JArray<int> cornersY = jvm::JArray<int>{(int)minY, (int)minY, (int)minY, (int)minY, (int)maxY, (int)maxY, (int)maxY, (int)maxY};
            for (int ci = 0; ci < 8; ci++) {
                int bx = cornersX[ci];
                int by = cornersY[ci];
                int bz = cornersZ[ci];
                int temp = 0;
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
                    int sx = jvm::idiv((bx << 9), bz);
                    int sy = jvm::idiv((temp << 9), bz);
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
                if (pickable) {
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
    for (v = 0; v < vertexCount; v++) {
        x = vertexX[v];
        y = vertexY[v];
        z = vertexZ[v];
        int w = 0;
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
        vertexDepth[v] = z - b;
        if (z >= 50) {
            vertexScreenX[v] = cx + jvm::idiv((x << 9), z);
            vertexScreenY[v] = cy + jvm::idiv((w << 9), z);
        } else {
            vertexScreenX[v] = -5000;
            project1 = true;
        }
        if (project) {
            projectSceneX[v] = x;
            projectSceneY[v] = w;
            projectSceneZ[v] = z;
        }
    }
    try {
        draw(project1, needsPicking, key, b - d, c - d + 2, plane, particleSystem);
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
    }
}

jvm::Ref<SoftwareModel> SoftwareModel::alignToTerrain(int type, int blendFactor, jvm::JArray<jvm::JArray<int> > tileHeights, jvm::JArray<jvm::JArray<int> > renderHeights, int sceneX, int baseHeight, int sceneZ, bool makeCopy) {
    if (!boundsValid) {
        calculateBounds();
    }
    int worldMinX = sceneX + minX;
    int worldMaxX = sceneX + maxX;
    int worldMinZ = sceneZ + minZ;
    int worldMaxZ = sceneZ + maxZ;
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
        result->vertexCount = vertexCount;
        result->triangleCount = triangleCount;
        result->texturedFaceCount = texturedFaceCount;
        result->triangleVertexA = triangleVertexA;
        result->triangleVertexB = triangleVertexB;
        result->triangleVertexC = triangleVertexC;
        result->faceColorA = faceColorA;
        result->faceColorB = faceColorB;
        result->triangleInfo = triangleInfo;
        result->trianglePriorities = trianglePriorities;
        result->triangleTextureIndex = triangleTextureIndex;
        result->triangleTextures = triangleTextures;
        result->triangleColors = triangleColors;
        result->triangleAlpha = triangleAlpha;
        result->priority = priority;
        result->textureFacesP = textureFacesP;
        result->textureFacesM = textureFacesM;
        result->textureFacesN = textureFacesN;
        result->boneVertices = boneVertices;
        result->boneTriangles = boneTriangles;
        result->vertexSources = vertexSources;
        result->triangleSources = triangleSources;
        result->pickable = pickable;
        if (type == 3) {
            result->vertexX = ArrayUtils::copyOfNullable(vertexX);
            result->vertexY = ArrayUtils::copyOfNullable(vertexY);
            result->vertexZ = ArrayUtils::copyOfNullable(vertexZ);
        } else {
            result->vertexX = vertexX;
            result->vertexY = jvm::JArray<int>(result->vertexCount);
            result->vertexZ = vertexZ;
        }
    } else {
        result = jvm::Ref<SoftwareModel>(this);
    }
    int v = 0;
    int wx = 0;
    int wz = 0;
    int fracX = 0;
    int fracZ = 0;
    int tileX = 0;
    int tileZ = 0;
    int heightA = 0;
    int heightB = 0;
    int height = 0;
    if (type == 1) {
        for (v = 0; v < result->vertexCount; v++) {
            wx = vertexX[v] + sceneX;
            wz = vertexZ[v] + sceneZ;
            fracX = wx & 0x7F;
            fracZ = wz & 0x7F;
            tileX = wx >> 7;
            tileZ = wz >> 7;
            heightA = (tileHeights[tileX][tileZ] * (128 - fracX) + tileHeights[tileX + 1][tileZ] * fracX) >> 7;
            heightB = (tileHeights[tileX][tileZ + 1] * (128 - fracX) + tileHeights[tileX + 1][tileZ + 1] * fracX) >> 7;
            height = (heightA * (128 - fracZ) + heightB * fracZ) >> 7;
            result->vertexY[v] = vertexY[v] + height - baseHeight;
        }
    } else {
        int interpHeight = 0;
        if (type == 2) {
            for (v = 0; v < result->vertexCount; v++) {
                wx = jvm::idiv((vertexY[v] << 16), minY);
                if (wx < blendFactor) {
                    wz = vertexX[v] + sceneX;
                    fracX = vertexZ[v] + sceneZ;
                    fracZ = wz & 0x7F;
                    tileX = fracX & 0x7F;
                    tileZ = wz >> 7;
                    heightA = fracX >> 7;
                    heightB = (tileHeights[tileZ][heightA] * (128 - fracZ) + tileHeights[tileZ + 1][heightA] * fracZ) >> 7;
                    height = (tileHeights[tileZ][heightA + 1] * (128 - fracZ) + tileHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                    interpHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                    result->vertexY[v] = vertexY[v] + jvm::idiv((interpHeight - baseHeight) * (blendFactor - wx), blendFactor);
                } else {
                    result->vertexY[v] = vertexY[v];
                }
            }
        } else if (type == 3) {
            v = (blendFactor & 0xFF) * 4;
            wx = ((blendFactor >> 8) & 0xFF) * 4;
            result->alignToTerrain(tileHeights, sceneX, baseHeight, sceneZ, v, wx);
        } else if (type == 4) {
            v = maxY - minY;
            for (wx = 0; wx < vertexCount; wx++) {
                wz = vertexX[wx] + sceneX;
                fracX = vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightA = fracX >> 7;
                heightB = (renderHeights[tileZ][heightA] * (128 - fracZ) + renderHeights[tileZ + 1][heightA] * fracZ) >> 7;
                height = (renderHeights[tileZ][heightA + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                interpHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                result->vertexY[wx] = vertexY[wx] + interpHeight + v - baseHeight;
            }
        } else if (type == 5) {
            v = maxY - minY;
            for (wx = 0; wx < vertexCount; wx++) {
                wz = vertexX[wx] + sceneX;
                fracX = vertexZ[wx] + sceneZ;
                fracZ = wz & 0x7F;
                tileX = fracX & 0x7F;
                tileZ = wz >> 7;
                heightA = fracX >> 7;
                heightB = (tileHeights[tileZ][heightA] * (128 - fracZ) + tileHeights[tileZ + 1][heightA] * fracZ) >> 7;
                height = (tileHeights[tileZ][heightA + 1] * (128 - fracZ) + tileHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                interpHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                heightB = (renderHeights[tileZ][heightA] * (128 - fracZ) + renderHeights[tileZ + 1][heightA] * fracZ) >> 7;
                height = (renderHeights[tileZ][heightA + 1] * (128 - fracZ) + renderHeights[tileZ + 1][heightA + 1] * fracZ) >> 7;
                int renderHeight = (heightB * (128 - tileX) + height * tileX) >> 7;
                int heightDiff = interpHeight - renderHeight;
                result->vertexY[wx] = ((jvm::idiv((vertexY[wx] << 8), v) * heightDiff) >> 8) - (baseHeight - interpHeight);
            }
        }
    }
    result->boundsValid = false;
    return result;
}

void SoftwareModel::rotateCounterClockwise() {
    for (int i = 0; i < vertexCount; i++) {
        int temp = vertexX[i];
        vertexX[i] = vertexZ[i];
        vertexZ[i] = -temp;
    }
    boundsValid = false;
}

void SoftwareModel::setCamera(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int64_t key) {
    try {
        if (!boundsValid) {
            calculateBounds();
        }
        int cx = Rasteriser::centerX;
        int cy = Rasteriser::centerY;
        int sinZero = MathUtils::sin[0];
        int cosZero = MathUtils::cos[0];
        int sinYaw = MathUtils::sin[yaw];
        int cosYaw = MathUtils::cos[yaw];
        int sinRoll = MathUtils::sin[roll];
        int cosRoll = MathUtils::cos[roll];
        int sinPitch = MathUtils::sin[pitch];
        int cosPitch = MathUtils::cos[pitch];
        int cameraDist = (offsetY * sinPitch + offsetZ * cosPitch) >> 16;
        for (int v = 0; v < vertexCount; v++) {
            int x = vertexX[v];
            int y = vertexY[v];
            int z = vertexZ[v];
            int temp = 0;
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
            vertexDepth[v] = z - cameraDist;
            vertexScreenX[v] = cx + jvm::idiv((x << 9), z);
            vertexScreenY[v] = cy + jvm::idiv((temp << 9), z);
            if (texturedFaceCount > 0) {
                projectSceneX[v] = x;
                projectSceneY[v] = temp;
                projectSceneZ[v] = z;
            }
        }
        draw(false, (key >= INT64_C(0)) || false, key, (int)lengthXYZ, lengthXYZ << 1, Player::plane, nullptr);
    } catch (const jvm::RuntimeException&) {
    }
}

void SoftwareModel::drawProjectedTriangle(int index) {
    int cx = Rasteriser::centerX;
    int cy = Rasteriser::centerY;
    int clipCount = 0;
    int vertA = triangleVertexA[index];
    int vertB = triangleVertexB[index];
    int vertC = triangleVertexC[index];
    int depthA = projectSceneZ[vertA];
    int depthB = projectSceneZ[vertB];
    int depthC = projectSceneZ[vertC];
    if (triangleAlpha == nullptr) {
        Rasteriser::alpha = 0;
    } else {
        Rasteriser::alpha = triangleAlpha[index] & 0xFF;
    }
    int xA = 0;
    int xB = 0;
    int xC = 0;
    int yA = 0;
    if (depthA >= 50) {
        clippedScreenX[0] = vertexScreenX[vertA];
        clippedScreenY[0] = vertexScreenY[vertA];
        clipCount++;
        clippedLightness[0] = faceColorA[index] & 0xFFFF;
    } else {
        xA = projectSceneX[vertA];
        xB = projectSceneY[vertA];
        xC = faceColorA[index] & 0xFFFF;
        if (depthC >= 50) {
            yA = (50 - depthA) * MathUtils::reciprical16[depthC - depthA];
            clippedScreenX[0] = cx + ((xA + (((projectSceneX[vertC] - xA) * yA) >> 16)) << 9) / 50;
            clippedScreenY[0] = cy + ((xB + (((projectSceneY[vertC] - xB) * yA) >> 16)) << 9) / 50;
            clipCount++;
            clippedLightness[0] = xC + ((((triangleInfo[index] & 0xFFFF) - xC) * yA) >> 16);
        }
        if (depthB >= 50) {
            yA = (50 - depthA) * MathUtils::reciprical16[depthB - depthA];
            clippedScreenX[clipCount] = cx + ((xA + (((projectSceneX[vertB] - xA) * yA) >> 16)) << 9) / 50;
            clippedScreenY[clipCount] = cy + ((xB + (((projectSceneY[vertB] - xB) * yA) >> 16)) << 9) / 50;
            clippedLightness[clipCount++] = xC + ((((faceColorB[index] & 0xFFFF) - xC) * yA) >> 16);
        }
    }
    if (depthB >= 50) {
        clippedScreenX[clipCount] = vertexScreenX[vertB];
        clippedScreenY[clipCount] = vertexScreenY[vertB];
        clippedLightness[clipCount++] = faceColorB[index] & 0xFFFF;
    } else {
        xA = projectSceneX[vertB];
        xB = projectSceneY[vertB];
        xC = faceColorB[index] & 0xFFFF;
        if (depthA >= 50) {
            yA = (50 - depthB) * MathUtils::reciprical16[depthA - depthB];
            clippedScreenX[clipCount] = cx + ((xA + (((projectSceneX[vertA] - xA) * yA) >> 16)) << 9) / 50;
            clippedScreenY[clipCount] = cy + ((xB + (((projectSceneY[vertA] - xB) * yA) >> 16)) << 9) / 50;
            clippedLightness[clipCount++] = xC + ((((faceColorA[index] & 0xFFFF) - xC) * yA) >> 16);
        }
        if (depthC >= 50) {
            yA = (50 - depthB) * MathUtils::reciprical16[depthC - depthB];
            clippedScreenX[clipCount] = cx + ((xA + (((projectSceneX[vertC] - xA) * yA) >> 16)) << 9) / 50;
            clippedScreenY[clipCount] = cy + ((xB + (((projectSceneY[vertC] - xB) * yA) >> 16)) << 9) / 50;
            clippedLightness[clipCount++] = xC + ((((triangleInfo[index] & 0xFFFF) - xC) * yA) >> 16);
        }
    }
    if (depthC >= 50) {
        clippedScreenX[clipCount] = vertexScreenX[vertC];
        clippedScreenY[clipCount] = vertexScreenY[vertC];
        clippedLightness[clipCount++] = triangleInfo[index] & 0xFFFF;
    } else {
        xA = projectSceneX[vertC];
        xB = projectSceneY[vertC];
        xC = triangleInfo[index] & 0xFFFF;
        if (depthB >= 50) {
            yA = (50 - depthC) * MathUtils::reciprical16[depthB - depthC];
            clippedScreenX[clipCount] = cx + ((xA + (((projectSceneX[vertB] - xA) * yA) >> 16)) << 9) / 50;
            clippedScreenY[clipCount] = cy + ((xB + (((projectSceneY[vertB] - xB) * yA) >> 16)) << 9) / 50;
            clippedLightness[clipCount++] = xC + ((((faceColorB[index] & 0xFFFF) - xC) * yA) >> 16);
        }
        if (depthA >= 50) {
            yA = (50 - depthC) * MathUtils::reciprical16[depthA - depthC];
            clippedScreenX[clipCount] = cx + ((xA + (((projectSceneX[vertA] - xA) * yA) >> 16)) << 9) / 50;
            clippedScreenY[clipCount] = cy + ((xB + (((projectSceneY[vertA] - xB) * yA) >> 16)) << 9) / 50;
            clippedLightness[clipCount++] = xC + ((((faceColorA[index] & 0xFFFF) - xC) * yA) >> 16);
        }
    }
    xA = clippedScreenX[0];
    xB = clippedScreenX[1];
    xC = clippedScreenX[2];
    yA = clippedScreenY[0];
    int yB = clippedScreenY[1];
    int yC = clippedScreenY[2];
    Rasteriser::testX = false;
    int texVertA = 0;
    int texVertB = 0;
    int texVertC = 0;
    int texIdx = 0;
    if (clipCount == 3) {
        if ((xA < 0) || (xB < 0) || (xC < 0) || (xA > Rasteriser::width) || (xB > Rasteriser::width) || (xC > Rasteriser::width)) {
            Rasteriser::testX = true;
        }
        if (triangleTextures != nullptr && triangleTextures[index] != -1) {
            if ((triangleTextureIndex == nullptr) || (triangleTextureIndex[index] == -1)) {
                texVertA = vertA;
                texVertB = vertB;
                texVertC = vertC;
            } else {
                texIdx = triangleTextureIndex[index] & 0xFF;
                texVertA = textureFacesP[texIdx];
                texVertB = textureFacesM[texIdx];
                texVertC = textureFacesN[texIdx];
            }
            if (triangleInfo[index] == -1) {
                Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, faceColorA[index], faceColorA[index], faceColorA[index], projectSceneX[texVertA], projectSceneX[texVertB], projectSceneX[texVertC], projectSceneY[texVertA], projectSceneY[texVertB], projectSceneY[texVertC], projectSceneZ[texVertA], projectSceneZ[texVertB], projectSceneZ[texVertC], (int)triangleTextures[index]);
            } else {
                Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, clippedLightness[0], clippedLightness[1], clippedLightness[2], projectSceneX[texVertA], projectSceneX[texVertB], projectSceneX[texVertC], projectSceneY[texVertA], projectSceneY[texVertB], projectSceneY[texVertC], projectSceneZ[texVertA], projectSceneZ[texVertB], projectSceneZ[texVertC], (int)triangleTextures[index]);
            }
        } else if (triangleInfo[index] == -1) {
            Rasteriser::fillTriangle(yA, yB, yC, xA, xB, xC, Rasteriser::palette[faceColorA[index] & 0xFFFF]);
        } else {
            Rasteriser::fillGouraudTriangle(yA, yB, yC, xA, xB, xC, clippedLightness[0], clippedLightness[1], clippedLightness[2]);
        }
    }
    if (clipCount != 4) {
        return;
    }
    if ((xA < 0) || (xB < 0) || (xC < 0) || (xA > Rasteriser::width) || (xB > Rasteriser::width) || (xC > Rasteriser::width) || (clippedScreenX[3] < 0) || (clippedScreenX[3] > Rasteriser::width)) {
        Rasteriser::testX = true;
    }
    if (triangleTextures != nullptr && triangleTextures[index] != -1) {
        if ((triangleTextureIndex == nullptr) || (triangleTextureIndex[index] == -1)) {
            texVertA = vertA;
            texVertB = vertB;
            texVertC = vertC;
        } else {
            texIdx = triangleTextureIndex[index] & 0xFF;
            texVertA = textureFacesP[texIdx];
            texVertB = textureFacesM[texIdx];
            texVertC = textureFacesN[texIdx];
        }
        int16_t texture = triangleTextures[index];
        if (triangleInfo[index] == -1) {
            Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, faceColorA[index], faceColorA[index], faceColorA[index], projectSceneX[texVertA], projectSceneX[texVertB], projectSceneX[texVertC], projectSceneY[texVertA], projectSceneY[texVertB], projectSceneY[texVertC], projectSceneZ[texVertA], projectSceneZ[texVertB], projectSceneZ[texVertC], (int)texture);
            Rasteriser::fillTexturedAlphaTriangle(yA, yC, clippedScreenY[3], xA, xC, clippedScreenX[3], faceColorA[index], faceColorA[index], faceColorA[index], projectSceneX[texVertA], projectSceneX[texVertB], projectSceneX[texVertC], projectSceneY[texVertA], projectSceneY[texVertB], projectSceneY[texVertC], projectSceneZ[texVertA], projectSceneZ[texVertB], projectSceneZ[texVertC], (int)texture);
        } else {
            Rasteriser::fillTexturedAlphaTriangle(yA, yB, yC, xA, xB, xC, clippedLightness[0], clippedLightness[1], clippedLightness[2], projectSceneX[texVertA], projectSceneX[texVertB], projectSceneX[texVertC], projectSceneY[texVertA], projectSceneY[texVertB], projectSceneY[texVertC], projectSceneZ[texVertA], projectSceneZ[texVertB], projectSceneZ[texVertC], (int)texture);
            Rasteriser::fillTexturedAlphaTriangle(yA, yC, clippedScreenY[3], xA, xC, clippedScreenX[3], clippedLightness[0], clippedLightness[2], clippedLightness[3], projectSceneX[texVertA], projectSceneX[texVertB], projectSceneX[texVertC], projectSceneY[texVertA], projectSceneY[texVertB], projectSceneY[texVertC], projectSceneZ[texVertA], projectSceneZ[texVertB], projectSceneZ[texVertC], (int)texture);
        }
    } else if (triangleInfo[index] == -1) {
        texVertA = Rasteriser::palette[faceColorA[index] & 0xFFFF];
        Rasteriser::fillTriangle(yA, yB, yC, xA, xB, xC, texVertA);
        Rasteriser::fillTriangle(yA, yC, clippedScreenY[3], xA, xC, clippedScreenX[3], texVertA);
    } else {
        Rasteriser::fillGouraudTriangle(yA, yB, yC, xA, xB, xC, clippedLightness[0], clippedLightness[1], clippedLightness[2]);
        Rasteriser::fillGouraudTriangle(yA, yC, clippedScreenY[3], xA, xC, clippedScreenX[3], clippedLightness[0], clippedLightness[2], clippedLightness[3]);
    }
}

int SoftwareModel::getMaxZ() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)maxZ;
}

void SoftwareModel::resize(int scaleX, int scaleY, int scaleZ) {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] = vertexX[i] * scaleX / 128;
        vertexY[i] = vertexY[i] * scaleY / 128;
        vertexZ[i] = vertexZ[i] * scaleZ / 128;
    }
    boundsValid = false;
}

jvm::Ref<Model> SoftwareModel::copyForAnimation(bool shareAlpha, bool shareColors, bool shareNormals) {
    if (!shareAlpha && SoftwareModel::animCopyAlpha.length() < triangleCount) {
        animCopyAlpha = jvm::JArray<int8_t>(triangleCount + 100);
    }
    if (!shareColors && SoftwareModel::animCopyColors.length() < triangleCount) {
        animCopyFaceColorA = jvm::JArray<int>(triangleCount + 100);
        animCopyFaceColorB = jvm::JArray<int>(triangleCount + 100);
        animCopyFaceColorC = jvm::JArray<int>(triangleCount + 100);
        animCopyColors = jvm::JArray<int16_t>(triangleCount + 100);
    }
    return copy(shareAlpha, shareColors, animCopyTarget, animCopyAlpha, animCopyColors, animCopyFaceColorA, animCopyFaceColorB, animCopyFaceColorC);
}

int SoftwareModel::getLengthXZ() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)lengthXZ;
}

jvm::Ref<Model> SoftwareModel::mergeWith(jvm::Ref<Model> source) {
    return jvm::jnew<SoftwareModel>(jvm::JArray<jvm::Ref<SoftwareModel> >{jvm::Ref<SoftwareModel>(this), jvm::jcast<SoftwareModel>(source)}, 2);
}

int SoftwareModel::getMaxX() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)maxX;
}

void SoftwareModel::resetAfterAnimation() {
    if (colorsModified) {
        recalculateTriangleColors();
        colorsModified = false;
    }
    boundsValid = false;
}

void SoftwareModel::rotateY(int angle) {
    int sinAngle = MathUtils::sin[angle];
    int cosAngle = MathUtils::cos[angle];
    for (int i = 0; i < vertexCount; i++) {
        int newX = (vertexZ[i] * sinAngle + vertexX[i] * cosAngle) >> 16;
        vertexZ[i] = (vertexZ[i] * cosAngle - vertexX[i] * sinAngle) >> 16;
        vertexX[i] = newX;
    }
    boundsValid = false;
}

void SoftwareModel::transformBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed) {
    int labelCount = labels.length();
    int count = 0;
    int i = 0;
    int vertIdx = 0;
    int sinAngle = 0;
    if (transformType == 0) {
        count = 0;
        originX = 0;
        originY = 0;
        originZ = 0;
        for (i = 0; i < labelCount; i++) {
            int label = labels[i];
            if (label < boneVertices.length()) {
                jvm::JArray<int> vertices = boneVertices[label];
                for (vertIdx = 0; vertIdx < vertices.length(); vertIdx++) {
                    sinAngle = vertices[vertIdx];
                    originX += vertexX[sinAngle];
                    originY += vertexY[sinAngle];
                    originZ += vertexZ[sinAngle];
                    count++;
                }
            }
        }
        if (count > 0) {
            originX = jvm::idiv(originX, count) + transformX;
            originY = jvm::idiv(originY, count) + transformY;
            originZ = jvm::idiv(originZ, count) + transformZ;
        } else {
            originX = transformX;
            originY = transformY;
            originZ = transformZ;
        }
        return;
    }
    jvm::JArray<int> boneVerts;
    int k = 0;
    if (transformType == 1) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneVertices.length()) {
                boneVerts = boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    vertexX[vertIdx] += transformX;
                    vertexY[vertIdx] += transformY;
                    vertexZ[vertIdx] += transformZ;
                }
            }
        }
        return;
    }
    int cosAngle = 0;
    int temp = 0;
    if (transformType == 2) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneVertices.length()) {
                boneVerts = boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    vertexX[vertIdx] -= originX;
                    vertexY[vertIdx] -= originY;
                    vertexZ[vertIdx] -= originZ;
                    if (transformZ != 0) {
                        sinAngle = MathUtils::sin[transformZ];
                        cosAngle = MathUtils::cos[transformZ];
                        temp = (vertexY[vertIdx] * sinAngle + vertexX[vertIdx] * cosAngle + 32767) >> 16;
                        vertexY[vertIdx] = (vertexY[vertIdx] * cosAngle + 32767 - vertexX[vertIdx] * sinAngle) >> 16;
                        vertexX[vertIdx] = temp;
                    }
                    if (transformX != 0) {
                        sinAngle = MathUtils::sin[transformX];
                        cosAngle = MathUtils::cos[transformX];
                        temp = (vertexY[vertIdx] * cosAngle + 32767 - vertexZ[vertIdx] * sinAngle) >> 16;
                        vertexZ[vertIdx] = (vertexY[vertIdx] * sinAngle + vertexZ[vertIdx] * cosAngle + 32767) >> 16;
                        vertexY[vertIdx] = temp;
                    }
                    if (transformY != 0) {
                        sinAngle = MathUtils::sin[transformY];
                        cosAngle = MathUtils::cos[transformY];
                        temp = (vertexZ[vertIdx] * sinAngle + vertexX[vertIdx] * cosAngle + 32767) >> 16;
                        vertexZ[vertIdx] = (vertexZ[vertIdx] * cosAngle + 32767 - vertexX[vertIdx] * sinAngle) >> 16;
                        vertexX[vertIdx] = temp;
                    }
                    vertexX[vertIdx] += originX;
                    vertexY[vertIdx] += originY;
                    vertexZ[vertIdx] += originZ;
                }
            }
        }
    } else if (transformType == 3) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneVertices.length()) {
                boneVerts = boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    vertexX[vertIdx] -= originX;
                    vertexY[vertIdx] -= originY;
                    vertexZ[vertIdx] -= originZ;
                    vertexX[vertIdx] = vertexX[vertIdx] * transformX / 128;
                    vertexY[vertIdx] = vertexY[vertIdx] * transformY / 128;
                    vertexZ[vertIdx] = vertexZ[vertIdx] * transformZ / 128;
                    vertexX[vertIdx] += originX;
                    vertexY[vertIdx] += originY;
                    vertexZ[vertIdx] += originZ;
                }
            }
        }
    } else if (transformType == 5) {
        if (boneTriangles != nullptr && triangleAlpha != nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < boneTriangles.length()) {
                    boneVerts = boneTriangles[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        sinAngle = (triangleAlpha[vertIdx] & 0xFF) + transformX * 8;
                        if (sinAngle < 0) {
                            sinAngle = 0;
                        } else if (sinAngle > 255) {
                            sinAngle = 255;
                        }
                        triangleAlpha[vertIdx] = (int8_t)sinAngle;
                    }
                }
            }
        }
    } else if (transformType == 7 && boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneTriangles.length()) {
                boneVerts = boneTriangles[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    sinAngle = triangleColors[vertIdx] & 0xFFFF;
                    cosAngle = (sinAngle >> 10) & 0x3F;
                    temp = (sinAngle >> 7) & 0x7;
                    int lightness = sinAngle & 0x7F;
                    int newHue = (cosAngle + transformX) & 0x3F;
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
                    triangleColors[vertIdx] = (int16_t)((newHue << 10) | (temp << 7) | lightness);
                }
                colorsModified = true;
            }
        }
    }
}

bool SoftwareModel::pointWithinTriangle(int x, int y, int yA, int yB, int yC, int xA, int xB, int xC) {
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

jvm::Ref<Model> SoftwareModel::copyForEntity(bool shareAlpha, bool shareColors, bool shareNormals) {
    if (!shareAlpha && SoftwareModel::entityCopyAlpha.length() < triangleCount) {
        entityCopyAlpha = jvm::JArray<int8_t>(triangleCount + 100);
    }
    if (!shareColors && SoftwareModel::entityCopyColors.length() < triangleCount) {
        entityCopyFaceColorA = jvm::JArray<int>(triangleCount + 100);
        entityCopyFaceColorB = jvm::JArray<int>(triangleCount + 100);
        entityCopyFaceColorC = jvm::JArray<int>(triangleCount + 100);
        entityCopyColors = jvm::JArray<int16_t>(triangleCount + 100);
    }
    return copy(shareAlpha, shareColors, entityCopyTarget, entityCopyAlpha, entityCopyColors, entityCopyFaceColorA, entityCopyFaceColorB, entityCopyFaceColorC);
}

void SoftwareModel::draw(bool projected, bool picking, int64_t key, int depthOffset, int maxDepth, int roofHidePlane, jvm::Ref<ParticleSystem> particleSystem) {
    if (maxDepth >= 1600) {
        return;
    }
    int sortCount = 0;
    int deferredCount = 0;
    int i = 0;
    if (!useDepthSort) {
        for (i = 0; i < 1600; i++) {
            bucketCounts[i] = 0;
        }
        for (i = 0; i < 32; i++) {
            overflowBucketCounts[i] = 0;
        }
        overflowBucketCount = 0;
    }
    int vertA = 0;
    int vertB = 0;
    int pri = 0;
    int screenXA = 0;
    int screenXB = 0;
    int depth = 0;
    int p = 0;
    int n = 0;
    int m = 0;
    for (i = 0; i < triangleCount; i++) {
        if (triangleInfo[i] != -2) {
            vertA = triangleVertexA[i];
            vertB = triangleVertexB[i];
            pri = triangleVertexC[i];
            screenXA = vertexScreenX[vertA];
            screenXB = vertexScreenX[vertB];
            int screenXC = vertexScreenX[pri];
            if (projected && ((screenXA == -5000) || (screenXB == -5000) || (screenXC == -5000))) {
                depth = projectSceneX[vertA];
                p = projectSceneX[vertB];
                n = projectSceneX[pri];
                int sceneYA = projectSceneY[vertA];
                m = projectSceneY[vertB];
                int sceneYC = projectSceneY[pri];
                int sceneZA = projectSceneZ[vertA];
                int sceneZB = projectSceneZ[vertB];
                int sceneZC = projectSceneZ[pri];
                depth -= p;
                int dx2 = n - p;
                int dy1 = sceneYA - m;
                int dy2 = sceneYC - m;
                int dz1 = sceneZA - sceneZB;
                int dz2 = sceneZC - sceneZB;
                int normalX = dy1 * dz2 - dz1 * dy2;
                int normalY = dz1 * dx2 - depth * dz2;
                int normalZ = depth * dy2 - dy1 * dx2;
                if (p * normalX + m * normalY + sceneZB * normalZ > 0) {
                    projectTriangle[i] = true;
                    if (useDepthSort) {
                        triangleDepths[sortCount] = (vertexDepth[vertA] + vertexDepth[vertB] + vertexDepth[pri]) / 3;
                        depthTriangles[sortCount++] = i;
                    } else {
                        int bucketIdx = (vertexDepth[vertA] + vertexDepth[vertB] + vertexDepth[pri]) / 3 + depthOffset;
                        if (bucketCounts[bucketIdx] < 64) {
                            bucketTriangles[bucketIdx][bucketCounts[bucketIdx]++] = i;
                        } else {
                            int overflow = bucketCounts[bucketIdx];
                            if (overflow == 64) {
                                if (overflowBucketCount == 512) {
                                    continue;
                                }
                                bucketCounts[bucketIdx] = overflow = overflowBucketCount++ + 65;
                            }
                            overflow -= 65;
                            overflowBucketTriangles[overflow][overflowBucketCounts[overflow]++] = i;
                        }
                    }
                }
            } else {
                if (picking && pointWithinTriangle(GlModel::pickScreenX + Rasteriser::centerX, RawModel::pickScreenY + Rasteriser::centerY, vertexScreenY[vertA], vertexScreenY[vertB], vertexScreenY[pri], screenXA, screenXB, screenXC)) {
                    if (key >= INT64_C(0)) {
                        Model::pickResults[MiniMenu::pickResultCount++] = key;
                    }
                    if (false) {
                        (void)0;
                    }
                    picking = false;
                }
                if ((screenXA - screenXB) * (vertexScreenY[pri] - vertexScreenY[vertB]) - (vertexScreenY[vertA] - vertexScreenY[vertB]) * (screenXC - screenXB) > 0) {
                    projectTriangle[i] = false;
                    testTriangleX[i] = (screenXA < 0) || (screenXB < 0) || (screenXC < 0) || (screenXA > Rasteriser::width) || (screenXB > Rasteriser::width) || (screenXC > Rasteriser::width);
                    if (useDepthSort) {
                        triangleDepths[sortCount] = (vertexDepth[vertA] + vertexDepth[vertB] + vertexDepth[pri]) / 3;
                        depthTriangles[sortCount++] = i;
                    } else {
                        depth = (vertexDepth[vertA] + vertexDepth[vertB] + vertexDepth[pri]) / 3 + depthOffset;
                        if (bucketCounts[depth] < 64) {
                            bucketTriangles[depth][bucketCounts[depth]++] = i;
                        } else {
                            p = bucketCounts[depth];
                            if (p == 64) {
                                if (overflowBucketCount == 512) {
                                    continue;
                                }
                                bucketCounts[depth] = p = overflowBucketCount++ + 65;
                            }
                            p -= 65;
                            overflowBucketTriangles[p][overflowBucketCounts[p]++] = i;
                        }
                    }
                }
            }
        }
    }
    if (useDepthSort) {
        ArrayUtils::sort(0, sortCount - 1, triangleDepths, depthTriangles);
        if (trianglePriorities == nullptr) {
            for (i = 0; i < sortCount; i++) {
                drawTriangle(depthTriangles[i]);
            }
            return;
        }
        for (i = 0; i < 12; i++) {
            priorityTriangleCounts[i] = 0;
            lowTrianglePriority[i] = 0;
        }
        for (i = 0; i < sortCount; i++) {
            vertA = depthTriangles[i];
            vertB = triangleDepths[i];
            int8_t t = trianglePriorities[vertA];
            screenXA = priorityTriangleCounts[t]++;
            priorityTriangles[t][screenXA] = vertA;
            if (t < 10) {
                lowTrianglePriority[t] += vertB;
            } else if (t == 10) {
                normalTrianglePriority[screenXA] = vertB;
            } else {
                highTrianglePriority[screenXA] = vertB;
            }
        }
    } else {
        jvm::JArray<int> triBuffer;
        if (trianglePriorities == nullptr) {
            for (i = maxDepth - 1; i >= 0; i--) {
                vertA = bucketCounts[i];
                if (vertA > 0) {
                    vertB = vertA > 64 ? 64 : vertA;
                    triBuffer = bucketTriangles[i];
                    for (screenXA = 0; screenXA < vertB; screenXA++) {
                        screenXB = triBuffer[screenXA];
                        if (screenXB < 65536) {
                            drawTriangle(triBuffer[screenXA]);
                        }
                    }
                }
                if (vertA > 64) {
                    vertB = bucketCounts[i] - 64 - 1;
                    triBuffer = overflowBucketTriangles[vertB];
                    for (screenXA = 0; screenXA < overflowBucketCounts[vertB]; screenXA++) {
                        screenXB = triBuffer[screenXA];
                        if (screenXB < 65536) {
                            drawTriangle(triBuffer[screenXA]);
                        }
                    }
                }
            }
            return;
        }
        for (i = 0; i < 12; i++) {
            priorityTriangleCounts[i] = 0;
            lowTrianglePriority[i] = 0;
        }
        for (i = maxDepth - 1; i >= 0; i--) {
            vertA = bucketCounts[i];
            int8_t triPriority = 0;
            if (vertA > 0) {
                if (vertA > 64) {
                    vertB = 64;
                } else {
                    vertB = vertA;
                }
                triBuffer = bucketTriangles[i];
                for (screenXA = 0; screenXA < vertB; screenXA++) {
                    screenXB = triBuffer[screenXA];
                    if (screenXB < 65536) {
                        triPriority = trianglePriorities[screenXB];
                        depth = priorityTriangleCounts[triPriority]++;
                        priorityTriangles[triPriority][depth] = screenXB;
                        if (triPriority < 10) {
                            lowTrianglePriority[triPriority] += i;
                        } else if (triPriority == 10) {
                            normalTrianglePriority[depth] = i;
                        } else {
                            highTrianglePriority[depth] = i;
                        }
                    } else {
                        deferredTriangles[deferredCount++] = (screenXB >> 16) - 1;
                    }
                }
            }
            if (vertA > 64) {
                vertB = bucketCounts[i] - 64 - 1;
                triBuffer = overflowBucketTriangles[vertB];
                for (screenXA = 0; screenXA < overflowBucketCounts[vertB]; screenXA++) {
                    screenXB = triBuffer[screenXA];
                    if (screenXB < 65536) {
                        triPriority = trianglePriorities[screenXB];
                        depth = priorityTriangleCounts[triPriority]++;
                        priorityTriangles[triPriority][depth] = screenXB;
                        if (triPriority < 10) {
                            lowTrianglePriority[triPriority] += i;
                        } else if (triPriority == 10) {
                            normalTrianglePriority[depth] = i;
                        } else {
                            highTrianglePriority[depth] = i;
                        }
                    } else {
                        deferredTriangles[deferredCount++] = (screenXB >> 16) - 1;
                    }
                }
            }
        }
    }
    int minPriority = 0;
    if ((priorityTriangleCounts[1] > 0) || (priorityTriangleCounts[2] > 0)) {
        minPriority = jvm::idiv((lowTrianglePriority[1] + lowTrianglePriority[2]), (priorityTriangleCounts[1] + priorityTriangleCounts[2]));
    }
    int halfPriority = 0;
    if ((priorityTriangleCounts[3] > 0) || (priorityTriangleCounts[4] > 0)) {
        halfPriority = jvm::idiv((lowTrianglePriority[3] + lowTrianglePriority[4]), (priorityTriangleCounts[3] + priorityTriangleCounts[4]));
    }
    int maxPriority = 0;
    if ((priorityTriangleCounts[6] > 0) || (priorityTriangleCounts[8] > 0)) {
        maxPriority = jvm::idiv((lowTrianglePriority[6] + lowTrianglePriority[8]), (priorityTriangleCounts[6] + priorityTriangleCounts[8]));
    }
    int t = 0;
    int priorityTriangleCount = priorityTriangleCounts[10];
    jvm::JArray<int> triangles = priorityTriangles[10];
    jvm::JArray<int> priorities = normalTrianglePriority;
    if (priorityTriangleCount == 0) {
        t = 0;
        priorityTriangleCount = priorityTriangleCounts[11];
        triangles = priorityTriangles[11];
        priorities = highTrianglePriority;
    }
    if (priorityTriangleCount > 0) {
        pri = priorities[0];
    } else {
        pri = -1000;
    }
    for (p = 0; p < 10; p++) {
        while (p == 0 && pri > minPriority) {
            drawTriangle(triangles[t++]);
            if (t == priorityTriangleCount && triangles != priorityTriangles[11]) {
                t = 0;
                priorityTriangleCount = priorityTriangleCounts[11];
                triangles = priorityTriangles[11];
                priorities = highTrianglePriority;
            }
            if (t < priorityTriangleCount) {
                pri = priorities[t];
            } else {
                pri = -1000;
            }
        }
        while (p == 3 && pri > halfPriority) {
            drawTriangle(triangles[t++]);
            if (t == priorityTriangleCount && triangles != priorityTriangles[11]) {
                t = 0;
                priorityTriangleCount = priorityTriangleCounts[11];
                triangles = priorityTriangles[11];
                priorities = highTrianglePriority;
            }
            if (t < priorityTriangleCount) {
                pri = priorities[t];
            } else {
                pri = -1000;
            }
        }
        while (p == 5 && pri > maxPriority) {
            drawTriangle(triangles[t++]);
            if (t == priorityTriangleCount && triangles != priorityTriangles[11]) {
                t = 0;
                priorityTriangleCount = priorityTriangleCounts[11];
                triangles = priorityTriangles[11];
                priorities = highTrianglePriority;
            }
            if (t < priorityTriangleCount) {
                pri = priorities[t];
            } else {
                pri = -1000;
            }
        }
        n = priorityTriangleCounts[p];
        jvm::JArray<int> tris = priorityTriangles[p];
        for (m = 0; m < n; m++) {
            drawTriangle(tris[m]);
        }
    }
    while (pri != -1000) {
        drawTriangle(triangles[t++]);
        if (t == priorityTriangleCount && triangles != priorityTriangles[11]) {
            t = 0;
            triangles = priorityTriangles[11];
            priorityTriangleCount = priorityTriangleCounts[11];
            priorities = highTrianglePriority;
        }
        if (t < priorityTriangleCount) {
            pri = priorities[t];
        } else {
            pri = -1000;
        }
    }
}

void SoftwareModel::rotateClockwise() {
    for (int i = 0; i < vertexCount; i++) {
        int temp = vertexZ[i];
        vertexZ[i] = vertexX[i];
        vertexX[i] = -temp;
    }
    boundsValid = false;
}

void SoftwareModel::renderOnInterface(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int zoom) {
    try {
        if (!boundsValid) {
            calculateBounds();
        }
        int cx = Rasteriser::centerX;
        int cy = Rasteriser::centerY;
        int sinZero = MathUtils::sin[0];
        int cosZero = MathUtils::cos[0];
        int sinYaw = MathUtils::sin[yaw];
        int cosYaw = MathUtils::cos[yaw];
        int sinRoll = MathUtils::sin[roll];
        int cosRoll = MathUtils::cos[roll];
        int sinPitch = MathUtils::sin[pitch];
        int cosPitch = MathUtils::cos[pitch];
        int cameraDist = (offsetY * sinPitch + offsetZ * cosPitch) >> 16;
        for (int v = 0; v < vertexCount; v++) {
            int x = vertexX[v];
            int y = vertexY[v];
            int z = vertexZ[v];
            int temp = 0;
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
            vertexDepth[v] = z - cameraDist;
            vertexScreenX[v] = cx + jvm::idiv((x << 9), zoom);
            vertexScreenY[v] = cy + jvm::idiv((temp << 9), zoom);
            if (texturedFaceCount > 0) {
                projectSceneX[v] = x;
                projectSceneY[v] = temp;
                projectSceneZ[v] = z;
            }
        }
        draw(false, false, INT64_C(0), (int)lengthXYZ, lengthXYZ << 1, Player::plane, nullptr);
    } catch (const jvm::RuntimeException&) {
    }
}

void SoftwareModel::calculateBounds() {
    int minX = 32767;
    int minY = 32767;
    int minZ = 32767;
    int maxX = -32768;
    int maxY = -32768;
    int maxZ = -32768;
    int maxRadiusXZ = 0;
    int maxRadiusXYZ = 0;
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
        int radiusSq = x * x + z * z;
        if (radiusSq > maxRadiusXZ) {
            maxRadiusXZ = radiusSq;
        }
        radiusSq += y * y;
        if (radiusSq > maxRadiusXYZ) {
            maxRadiusXYZ = radiusSq;
        }
    }
    this->minX = (int16_t)minX;
    this->maxX = (int16_t)maxX;
    this->minY = (int16_t)minY;
    this->maxY = (int16_t)maxY;
    this->minZ = (int16_t)minZ;
    this->maxZ = (int16_t)maxZ;
    lengthXZ = (int16_t)jvm::d2i((std::sqrt((double)maxRadiusXZ) + 0.99));
    lengthXYZ = (int16_t)jvm::d2i((std::sqrt((double)maxRadiusXYZ) + 0.99));
    boundsValid = true;
}

int SoftwareModel::getMinX() {
    if (!boundsValid) {
        calculateBounds();
    }
    return (int)minX;
}

void SoftwareModel::transformMaskedBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed, int mask, jvm::JArray<int> matrix) {
    int labelCount = labels.length();
    int count = 0;
    int i = 0;
    int vertIdx = 0;
    int value = 0;
    int label = 0;
    if (transformType == 0) {
        count = 0;
        originX = 0;
        originY = 0;
        originZ = 0;
        for (i = 0; i < labelCount; i++) {
            label = labels[i];
            if (label < boneVertices.length()) {
                jvm::JArray<int> vertices = boneVertices[label];
                for (vertIdx = 0; vertIdx < vertices.length(); vertIdx++) {
                    value = vertices[vertIdx];
                    if ((vertexSources == nullptr) || ((mask & vertexSources[value]) != 0)) {
                        originX += vertexX[value];
                        originY += vertexY[value];
                        originZ += vertexZ[value];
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
    jvm::JArray<int> boneVerts;
    int k = 0;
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
            if (i < boneVertices.length()) {
                boneVerts = boneVertices[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    if ((vertexSources == nullptr) || ((mask & vertexSources[vertIdx]) != 0)) {
                        vertexX[vertIdx] += transformX;
                        vertexY[vertIdx] += transformY;
                        vertexZ[vertIdx] += transformZ;
                    }
                }
            }
        }
        return;
    }
    int cosAngle = 0;
    int rotA = 0;
    int rotB = 0;
    int cosY = 0;
    int sinY = 0;
    int cosZ = 0;
    int sinZ = 0;
    int sinXcosZ = 0;
    int sinXsinZ = 0;
    int py = 0;
    int pz = 0;
    int tx = 0;
    int tz = 0;
    int ox = 0;
    int oy = 0;
    int oz = 0;
    jvm::JArray<int> boneVerts2;
    int m = 0;
    int vi = 0;
    int rx = 0;
    int ry = 0;
    int rz = 0;
    if (transformType == 2) {
        if (matrix == nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < boneVertices.length()) {
                    boneVerts = boneVertices[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[vertIdx]) != 0)) {
                            vertexX[vertIdx] -= originX;
                            vertexY[vertIdx] -= originY;
                            vertexZ[vertIdx] -= originZ;
                            if (transformZ != 0) {
                                value = MathUtils::sin[transformZ];
                                cosAngle = MathUtils::cos[transformZ];
                                rotA = (vertexY[vertIdx] * value + vertexX[vertIdx] * cosAngle + 32767) >> 16;
                                vertexY[vertIdx] = (vertexY[vertIdx] * cosAngle + 32767 - vertexX[vertIdx] * value) >> 16;
                                vertexX[vertIdx] = rotA;
                            }
                            if (transformX != 0) {
                                value = MathUtils::sin[transformX];
                                cosAngle = MathUtils::cos[transformX];
                                rotA = (vertexY[vertIdx] * cosAngle + 32767 - vertexZ[vertIdx] * value) >> 16;
                                vertexZ[vertIdx] = (vertexY[vertIdx] * value + vertexZ[vertIdx] * cosAngle + 32767) >> 16;
                                vertexY[vertIdx] = rotA;
                            }
                            if (transformY != 0) {
                                value = MathUtils::sin[transformY];
                                cosAngle = MathUtils::cos[transformY];
                                rotA = (vertexZ[vertIdx] * value + vertexX[vertIdx] * cosAngle + 32767) >> 16;
                                vertexZ[vertIdx] = (vertexZ[vertIdx] * cosAngle + 32767 - vertexX[vertIdx] * value) >> 16;
                                vertexX[vertIdx] = rotA;
                            }
                            vertexX[vertIdx] += originX;
                            vertexY[vertIdx] += originY;
                            vertexZ[vertIdx] += originZ;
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
            if (originValid) {
                cosAngle = (matrix[0] * originX + matrix[3] * originY + matrix[6] * originZ + 16384) >> 15;
                rotA = (matrix[1] * originX + matrix[4] * originY + matrix[7] * originZ + 16384) >> 15;
                rotB = (matrix[2] * originX + matrix[5] * originY + matrix[8] * originZ + 16384) >> 15;
                cosAngle += k;
                rotA += vertIdx;
                rotB += value;
                originX = cosAngle;
                originY = rotA;
                originZ = rotB;
                originValid = false;
            }
            jvm::JArray<int> rotMatrix = jvm::JArray<int>(9);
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
            int px = (rotMatrix[0] * -originX + rotMatrix[1] * -originY + rotMatrix[2] * -originZ + 16384) >> 15;
            py = (rotMatrix[3] * -originX + rotMatrix[4] * -originY + rotMatrix[5] * -originZ + 16384) >> 15;
            pz = (rotMatrix[6] * -originX + rotMatrix[7] * -originY + rotMatrix[8] * -originZ + 16384) >> 15;
            tx = px + originX;
            int ty = py + originY;
            tz = pz + originZ;
            jvm::JArray<int> combinedMatrix = jvm::JArray<int>(9);
            for (ox = 0; ox < 3; ox++) {
                for (oy = 0; oy < 3; oy++) {
                    oz = 0;
                    for (int l = 0; l < 3; l++) {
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
            boneVerts2 = jvm::JArray<int>(9);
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
                if (rz < boneVertices.length()) {
                    jvm::JArray<int> vertArray = boneVertices[rz];
                    for (int n = 0; n < vertArray.length(); n++) {
                        int vIdx = vertArray[n];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[vIdx]) != 0)) {
                            int newX = (boneVerts2[0] * vertexX[vIdx] + boneVerts2[1] * vertexY[vIdx] + boneVerts2[2] * vertexZ[vIdx] + 16384) >> 15;
                            int newY = (boneVerts2[3] * vertexX[vIdx] + boneVerts2[4] * vertexY[vIdx] + boneVerts2[5] * vertexZ[vIdx] + 16384) >> 15;
                            int newZ = (boneVerts2[6] * vertexX[vIdx] + boneVerts2[7] * vertexY[vIdx] + boneVerts2[8] * vertexZ[vIdx] + 16384) >> 15;
                            int finalX = newX + m;
                            int finalY = newY + vi;
                            int finalZ = newZ + rx;
                            vertexX[vIdx] = finalX;
                            vertexY[vIdx] = finalY;
                            vertexZ[vIdx] = finalZ;
                        }
                    }
                }
            }
        }
    } else if (transformType == 3) {
        if (matrix == nullptr) {
            for (count = 0; count < labelCount; count++) {
                i = labels[count];
                if (i < boneVertices.length()) {
                    boneVerts = boneVertices[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[vertIdx]) != 0)) {
                            vertexX[vertIdx] -= originX;
                            vertexY[vertIdx] -= originY;
                            vertexZ[vertIdx] -= originZ;
                            vertexX[vertIdx] = vertexX[vertIdx] * transformX / 128;
                            vertexY[vertIdx] = vertexY[vertIdx] * transformY / 128;
                            vertexZ[vertIdx] = vertexZ[vertIdx] * transformZ / 128;
                            vertexX[vertIdx] += originX;
                            vertexY[vertIdx] += originY;
                            vertexZ[vertIdx] += originZ;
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
            if (originValid) {
                cosAngle = (matrix[0] * originX + matrix[3] * originY + matrix[6] * originZ + 16384) >> 15;
                rotA = (matrix[1] * originX + matrix[4] * originY + matrix[7] * originZ + 16384) >> 15;
                rotB = (matrix[2] * originX + matrix[5] * originY + matrix[8] * originZ + 16384) >> 15;
                cosAngle += k;
                rotA += vertIdx;
                rotB += value;
                originX = cosAngle;
                originY = rotA;
                originZ = rotB;
                originValid = false;
            }
            cosAngle = (transformX << 15) >> 7;
            rotA = (transformY << 15) >> 7;
            rotB = (transformZ << 15) >> 7;
            cosY = (cosAngle * -originX + 16384) >> 15;
            sinY = (rotA * -originY + 16384) >> 15;
            cosZ = (rotB * -originZ + 16384) >> 15;
            sinZ = cosY + originX;
            sinXcosZ = sinY + originY;
            sinXsinZ = cosZ + originZ;
            jvm::JArray<int> scaleMatrix = jvm::JArray<int>{(cosAngle * matrix[0] + 16384) >> 15, (cosAngle * matrix[3] + 16384) >> 15, (cosAngle * matrix[6] + 16384) >> 15, (rotA * matrix[1] + 16384) >> 15, (rotA * matrix[4] + 16384) >> 15, (rotA * matrix[7] + 16384) >> 15, (rotB * matrix[2] + 16384) >> 15, (rotB * matrix[5] + 16384) >> 15, (rotB * matrix[8] + 16384) >> 15};
            py = (cosAngle * k + 16384) >> 15;
            pz = (rotA * vertIdx + 16384) >> 15;
            tx = (rotB * value + 16384) >> 15;
            int offX = py + sinZ;
            int offY = pz + sinXcosZ;
            int offZ = tx + sinXsinZ;
            jvm::JArray<int> resultMatrix = jvm::JArray<int>(9);
            int m2 = 0;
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
                if (oz < boneVertices.length()) {
                    boneVerts2 = boneVertices[oz];
                    for (m = 0; m < boneVerts2.length(); m++) {
                        vi = boneVerts2[m];
                        if ((vertexSources == nullptr) || ((mask & vertexSources[vi]) != 0)) {
                            rx = (resultMatrix[0] * vertexX[vi] + resultMatrix[1] * vertexY[vi] + resultMatrix[2] * vertexZ[vi] + 16384) >> 15;
                            ry = (resultMatrix[3] * vertexX[vi] + resultMatrix[4] * vertexY[vi] + resultMatrix[5] * vertexZ[vi] + 16384) >> 15;
                            rz = (resultMatrix[6] * vertexX[vi] + resultMatrix[7] * vertexY[vi] + resultMatrix[8] * vertexZ[vi] + 16384) >> 15;
                            int outX = rx + tz;
                            int outY = ry + m2;
                            int outZ = rz + ox;
                            vertexX[vi] = outX;
                            vertexY[vi] = outY;
                            vertexZ[vi] = outZ;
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
                    boneVerts = boneTriangles[i];
                    for (k = 0; k < boneVerts.length(); k++) {
                        vertIdx = boneVerts[k];
                        if ((triangleSources == nullptr) || ((mask & triangleSources[vertIdx]) != 0)) {
                            value = (triangleAlpha[vertIdx] & 0xFF) + transformX * 8;
                            if (value < 0) {
                                value = 0;
                            } else if (value > 255) {
                                value = 255;
                            }
                            triangleAlpha[vertIdx] = (int8_t)value;
                        }
                    }
                }
            }
        }
    } else if (transformType == 7 && boneTriangles != nullptr) {
        for (count = 0; count < labelCount; count++) {
            i = labels[count];
            if (i < boneTriangles.length()) {
                boneVerts = boneTriangles[i];
                for (k = 0; k < boneVerts.length(); k++) {
                    vertIdx = boneVerts[k];
                    if ((triangleSources == nullptr) || ((mask & triangleSources[vertIdx]) != 0)) {
                        value = triangleColors[vertIdx] & 0xFFFF;
                        cosAngle = (value >> 10) & 0x3F;
                        rotA = (value >> 7) & 0x7;
                        rotB = value & 0x7F;
                        int newHue = (cosAngle + transformX) & 0x3F;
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
                        triangleColors[vertIdx] = (int16_t)((newHue << 10) | (rotA << 7) | rotB);
                    }
                }
                colorsModified = true;
            }
        }
    }
}

void SoftwareModel::transformShadowBone(int transformType, int transformX, int transformY, int transformZ) {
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
        } else if (transformType == 7) {
            for (i = 0; i < triangleCount; i++) {
                sinAngle = triangleColors[i] & 0xFFFF;
                cosAngle = (sinAngle >> 10) & 0x3F;
                temp = (sinAngle >> 7) & 0x7;
                int lightness = sinAngle & 0x7F;
                int newHue = (cosAngle + transformX) & 0x3F;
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
                triangleColors[i] = (int16_t)((newHue << 10) | (temp << 7) | lightness);
            }
            colorsModified = true;
        }
    }
}

void SoftwareModel::translate(int dx, int dy, int dz) {
    for (int i = 0; i < vertexCount; i++) {
        vertexX[i] += dx;
        vertexY[i] += dy;
        vertexZ[i] += dz;
    }
    boundsValid = false;
}

jvm::Ref<Model> SoftwareModel::copyForLoc(bool shareAlpha, bool shareColors, bool shareNormals) {
    if (!shareAlpha && SoftwareModel::locCopyAlpha.length() < triangleCount) {
        locCopyAlpha = jvm::JArray<int8_t>(triangleCount + 100);
    }
    if (!shareColors && SoftwareModel::locCopyColors.length() < triangleCount) {
        locCopyFaceColorA = jvm::JArray<int>(triangleCount + 100);
        locCopyFaceColorB = jvm::JArray<int>(triangleCount + 100);
        locCopyFaceColorC = jvm::JArray<int>(triangleCount + 100);
        locCopyColors = jvm::JArray<int16_t>(triangleCount + 100);
    }
    return copy(shareAlpha, shareColors, locCopyTarget, locCopyAlpha, locCopyColors, locCopyFaceColorA, locCopyFaceColorB, locCopyFaceColorC);
}

// static initializers, in Java's textual order
void SoftwareModel::clinit() {
    locCopyTarget = jvm::jnew<SoftwareModel>();
    entityCopyTarget = jvm::jnew<SoftwareModel>();
    animCopyTarget = jvm::jnew<SoftwareModel>();
    projectTriangle = jvm::JArray<bool>(4096);
    priorityTriangleCounts = jvm::JArray<int>(12);
    clippedScreenX = jvm::JArray<int>(10);
    vertexDepth = jvm::JArray<int>(4096);
    projectSceneZ = jvm::JArray<int>(4096);
    normalTrianglePriority = jvm::JArray<int>(4096);
    clippedScreenY = jvm::JArray<int>(10);
    projectSceneY = jvm::JArray<int>(4096);
    vertexScreenY = jvm::JArray<int>(4096);
    clippedLightness = jvm::JArray<int>(10);
    testTriangleX = jvm::JArray<bool>(4096);
    priorityTriangles = jvm::newArray2D<int>(12, 4096);
    highTrianglePriority = jvm::JArray<int>(4096);
    vertexScreenX = jvm::JArray<int>(4096);
    lowTrianglePriority = jvm::JArray<int>(12);
    projectSceneX = jvm::JArray<int>(4096);
    deferredTriangles = jvm::JArray<int>(8192);
    locCopyFaceColorA = jvm::JArray<int>(1);
    locCopyColors = jvm::JArray<int16_t>(1);
    locCopyAlpha = jvm::JArray<int8_t>(1);
    locCopyFaceColorB = jvm::JArray<int>(1);
    locCopyFaceColorC = jvm::JArray<int>(1);
    entityCopyFaceColorC = jvm::JArray<int>(1);
    entityCopyFaceColorA = jvm::JArray<int>(1);
    entityCopyAlpha = jvm::JArray<int8_t>(1);
    entityCopyFaceColorB = jvm::JArray<int>(1);
    entityCopyColors = jvm::JArray<int16_t>(1);
    animCopyFaceColorC = jvm::JArray<int>(1);
    animCopyColors = jvm::JArray<int16_t>(1);
    animCopyFaceColorA = jvm::JArray<int>(1);
    animCopyAlpha = jvm::JArray<int8_t>(1);
    animCopyFaceColorB = jvm::JArray<int>(1);
    {
        if (useDepthSort) {
            triangleDepths = jvm::JArray<int>(4096);
            depthTriangles = jvm::JArray<int>(4096);
        } else {
            bucketCounts = jvm::JArray<int>(1600);
            bucketTriangles = jvm::newArray2D<int>(1600, 64);
            overflowBucketCounts = jvm::JArray<int>(32);
            overflowBucketTriangles = jvm::newArray2D<int>(32, 512);
        }
    }
}

} // namespace rt4
