#include "rt4/Model.h"

#include <cmath>

#include "rt4/AnimBase.h"
#include "rt4/AnimFrame.h"
#include "rt4/AnimFrameset.h"
#include "rt4/Entity.h"
#include "rt4/ParticleSystem.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int64_t> Model::pickResults;

Model::Model() {
}

Model::~Model() {
}

int Model::interpolateHeight(jvm::JArray<jvm::JArray<int> > heightMap, int xFine, int yFine) {
    int tileX = xFine >> 7;
    int tileY = yFine >> 7;
    if ((tileX < 0) || (tileY < 0) || (tileX >= heightMap.length()) || (tileY >= heightMap[0].length())) {
        return 0;
    }
    int xFrac = xFine & 0x7F;
    int yFrac = yFine & 0x7F;
    int nearHeight = (heightMap[tileX][tileY] * (128 - xFrac) + heightMap[tileX + 1][tileY] * xFrac) >> 7;
    int farHeight = (heightMap[tileX][tileY + 1] * (128 - xFrac) + heightMap[tileX + 1][tileY + 1] * xFrac) >> 7;
    return (nearHeight * (128 - yFrac) + farHeight * yFrac) >> 7;
}

void Model::applyAnimationBlend(jvm::Ref<AnimBase> base, jvm::Ref<AnimFrame> frame1, jvm::Ref<AnimFrame> frame2, int tweenDelta, int tweenLength, jvm::JArray<bool> mask, bool maskValue, bool applyVertices, int partMask, jvm::JArray<int> partLabels) {
    int idx1 = 0;
    if ((frame2 == nullptr) || (tweenDelta == 0)) {
        for (idx1 = 0; idx1 < frame1->length; idx1++) {
            int16_t transformIndex = frame1->indices[idx1];
            if ((mask == nullptr) || (mask[transformIndex] == maskValue) || (base->types[transformIndex] == 0)) {
                int16_t prevOriginIndex = frame1->prevOriginIndices[idx1];
                int partBits = 0;
                if (prevOriginIndex != -1) {
                    partBits = partMask & base->parts[prevOriginIndex];
                    if (partBits == 65535) {
                        transformBone(0, base->bones[prevOriginIndex], 0, 0, 0, applyVertices);
                    } else {
                        transformMaskedBone(0, base->bones[prevOriginIndex], 0, 0, 0, applyVertices, partBits, partLabels);
                    }
                }
                partBits = partMask & base->parts[transformIndex];
                if (partBits == 65535) {
                    transformBone(base->types[transformIndex], base->bones[transformIndex], (int)frame1->x[idx1], (int)frame1->y[idx1], (int)frame1->z[idx1], applyVertices);
                } else {
                    transformMaskedBone(base->types[transformIndex], base->bones[transformIndex], (int)frame1->x[idx1], (int)frame1->y[idx1], (int)frame1->z[idx1], applyVertices, partBits, partLabels);
                }
            }
        }
        return;
    }
    idx1 = 0;
    int idx2 = 0;
    for (int i = 0; i < base->transforms; i++) {
        bool inFrame1 = idx1 < frame1->length && frame1->indices[idx1] == i;
        bool inFrame2 = idx2 < frame2->length && frame2->indices[idx2] == i;
        if (inFrame1 || inFrame2) {
            if ((mask == nullptr) || (mask[i] == maskValue) || (base->types[i] == 0)) {
                int16_t defaultVal = (int16_t)0;
                int transformType = base->types[i];
                if (transformType == 3) {
                    defaultVal = (int16_t)128;
                }
                int16_t x1 = 0;
                int16_t y1 = 0;
                int16_t z1 = 0;
                int16_t prevOrigin1 = 0;
                int8_t flags1 = 0;
                if (inFrame1) {
                    x1 = frame1->x[idx1];
                    y1 = frame1->y[idx1];
                    z1 = frame1->z[idx1];
                    prevOrigin1 = frame1->prevOriginIndices[idx1];
                    flags1 = frame1->flags[idx1];
                    idx1++;
                } else {
                    x1 = defaultVal;
                    y1 = defaultVal;
                    z1 = defaultVal;
                    prevOrigin1 = (int16_t)-1;
                    flags1 = (int8_t)0;
                }
                int16_t x2 = 0;
                int16_t y2 = 0;
                int16_t z2 = 0;
                int16_t prevOrigin2 = 0;
                int8_t flags2 = 0;
                if (inFrame2) {
                    x2 = frame2->x[idx2];
                    y2 = frame2->y[idx2];
                    z2 = frame2->z[idx2];
                    prevOrigin2 = frame2->prevOriginIndices[idx2];
                    flags2 = frame2->flags[idx2];
                    idx2++;
                } else {
                    x2 = defaultVal;
                    y2 = defaultVal;
                    z2 = defaultVal;
                    prevOrigin2 = (int16_t)-1;
                    flags2 = (int8_t)0;
                }
                int blendX = 0;
                int blendY = 0;
                int blendZ = 0;
                int partBits = 0;
                if (((flags1 & 0x2) != 0) || ((flags2 & 0x1) != 0)) {
                    blendX = (int)x1;
                    blendY = (int)y1;
                    blendZ = (int)z1;
                } else if (transformType == 2) {
                    partBits = (x2 - x1) & 0x7FF;
                    int deltaY = (y2 - y1) & 0x7FF;
                    int deltaZ = (z2 - z1) & 0x7FF;
                    if (partBits >= 1024) {
                        partBits -= 2048;
                    }
                    if (deltaY >= 1024) {
                        deltaY -= 2048;
                    }
                    if (deltaZ >= 1024) {
                        deltaZ -= 2048;
                    }
                    blendX = (x1 + jvm::idiv(partBits * tweenDelta, tweenLength)) & 0x7FF;
                    blendY = (y1 + jvm::idiv(deltaY * tweenDelta, tweenLength)) & 0x7FF;
                    blendZ = (z1 + jvm::idiv(deltaZ * tweenDelta, tweenLength)) & 0x7FF;
                } else if (transformType == 7) {
                    partBits = (x2 - x1) & 0x3F;
                    if (partBits >= 32) {
                        partBits -= 64;
                    }
                    blendX = (x1 + jvm::idiv(partBits * tweenDelta, tweenLength)) & 0x3F;
                    blendY = y1 + jvm::idiv((y2 - y1) * tweenDelta, tweenLength);
                    blendZ = z1 + jvm::idiv((z2 - z1) * tweenDelta, tweenLength);
                } else {
                    blendX = x1 + jvm::idiv((x2 - x1) * tweenDelta, tweenLength);
                    blendY = y1 + jvm::idiv((y2 - y1) * tweenDelta, tweenLength);
                    blendZ = z1 + jvm::idiv((z2 - z1) * tweenDelta, tweenLength);
                }
                if (prevOrigin1 != -1) {
                    partBits = partMask & base->parts[prevOrigin1];
                    if (partBits == 65535) {
                        transformBone(0, base->bones[prevOrigin1], 0, 0, 0, applyVertices);
                    } else {
                        transformMaskedBone(0, base->bones[prevOrigin1], 0, 0, 0, applyVertices, partBits, partLabels);
                    }
                } else if (prevOrigin2 != -1) {
                    partBits = partMask & base->parts[prevOrigin2];
                    if (partBits == 65535) {
                        transformBone(0, base->bones[prevOrigin2], 0, 0, 0, applyVertices);
                    } else {
                        transformMaskedBone(0, base->bones[prevOrigin2], 0, 0, 0, applyVertices, partBits, partLabels);
                    }
                }
                partBits = partMask & base->parts[i];
                if (partBits == 65535) {
                    transformBone(transformType, base->bones[i], blendX, blendY, blendZ, applyVertices);
                } else {
                    transformMaskedBone(transformType, base->bones[i], blendX, blendY, blendZ, applyVertices, partBits, partLabels);
                }
            } else {
                if (inFrame1) {
                    idx1++;
                }
                if (inFrame2) {
                    idx2++;
                }
            }
        }
    }
}

void Model::applyShadowAnimation(jvm::Ref<AnimFrameset> frameset, int frameIndex) {
    if ((frameIndex == -1) || !hasAnimationBones()) {
        return;
    }
    jvm::Ref<AnimFrame> frame = frameset->frames[frameIndex];
    jvm::Ref<AnimBase> base = frame->base;
    for (int i = 0; i < frame->length; i++) {
        int16_t transformIndex = frame->indices[i];
        if (base->shadow[transformIndex]) {
            if (frame->prevOriginIndices[i] != -1) {
                transformShadowBone(0, 0, 0, 0);
            }
            transformShadowBone(base->types[transformIndex], (int)frame->x[i], (int)frame->y[i], (int)frame->z[i]);
        }
    }
    resetAfterAnimation();
}

void Model::applyAnimation(jvm::Ref<AnimFrameset> frameset1, int frameIndex1, jvm::Ref<AnimFrameset> frameset2, int frameIndex2, int tweenDelta, int tweenLength, bool applyVertices) {
    if ((frameIndex1 == -1) || !hasAnimationBones()) {
        return;
    }
    jvm::Ref<AnimFrame> frame1 = frameset1->frames[frameIndex1];
    jvm::Ref<AnimBase> base = frame1->base;
    jvm::Ref<AnimFrame> frame2 = nullptr;
    if (frameset2 != nullptr) {
        frame2 = frameset2->frames[frameIndex2];
        if (frame2->base != base) {
            frame2 = nullptr;
        }
    }
    applyAnimationBlend(base, frame1, frame2, tweenDelta, tweenLength, nullptr, false, applyVertices, 65535, nullptr);
    resetAfterAnimation();
}

void Model::applyMaskedAnimation(jvm::Ref<AnimFrameset> frameset1, int frameIndex1, jvm::Ref<AnimFrameset> frameset2, int frameIndex2, int tweenDelta, int tweenLength, int partMask, bool applyVertices, jvm::JArray<int> partLabels) {
    if ((frameIndex1 == -1) || !hasAnimationBones()) {
        return;
    }
    jvm::Ref<AnimFrame> frame1 = frameset1->frames[frameIndex1];
    jvm::Ref<AnimBase> base = frame1->base;
    jvm::Ref<AnimFrame> frame2 = nullptr;
    if (frameset2 != nullptr) {
        frame2 = frameset2->frames[frameIndex2];
        if (frame2->base != base) {
            frame2 = nullptr;
        }
    }
    applyAnimationBlend(base, frame1, frame2, tweenDelta, tweenLength, nullptr, false, applyVertices, partMask, partLabels);
    resetAfterAnimation();
}

void Model::applyDualAnimation(jvm::Ref<AnimFrameset> frameset1, int frameIndex1, jvm::Ref<AnimFrameset> tweenFrameset1, int tweenIndex1, int tweenDelta1, int tweenLength1, jvm::Ref<AnimFrameset> frameset2, int frameIndex2, jvm::Ref<AnimFrameset> tweenFrameset2, int tweenIndex2, int tweenDelta2, int tweenLength2, jvm::JArray<bool> mask, bool applyVertices) {
    if (frameIndex1 == -1) {
        return;
    }
    if ((mask == nullptr) || (frameIndex2 == -1)) {
        applyAnimation(frameset1, frameIndex1, tweenFrameset1, tweenIndex1, tweenDelta1, tweenLength1, applyVertices);
    } else if (hasAnimationBones()) {
        jvm::Ref<AnimFrame> frame1 = frameset1->frames[frameIndex1];
        jvm::Ref<AnimBase> base = frame1->base;
        jvm::Ref<AnimFrame> tweenFrame1 = nullptr;
        if (tweenFrameset1 != nullptr) {
            tweenFrame1 = tweenFrameset1->frames[tweenIndex1];
            if (tweenFrame1->base != base) {
                tweenFrame1 = nullptr;
            }
        }
        jvm::Ref<AnimFrame> frame2 = frameset2->frames[frameIndex2];
        jvm::Ref<AnimFrame> tweenFrame2 = nullptr;
        if (tweenFrameset2 != nullptr) {
            tweenFrame2 = tweenFrameset2->frames[tweenIndex2];
            if (tweenFrame2->base != base) {
                tweenFrame2 = nullptr;
            }
        }
        applyAnimationBlend(base, frame1, tweenFrame1, tweenDelta1, tweenLength1, mask, false, applyVertices, 65535, nullptr);
        transformBone(0, jvm::JArray<int>(0), 0, 0, 0, applyVertices);
        applyAnimationBlend(base, frame2, tweenFrame2, tweenDelta2, tweenLength2, mask, true, applyVertices, 65535, nullptr);
        resetAfterAnimation();
    }
}

void Model::alignToTerrain(jvm::JArray<jvm::JArray<int> > heightMap, int xFine, int height, int yFine, int sizeX, int sizeY) {
    int halfNegX = -sizeX / 2;
    int halfNegY = -sizeY / 2;
    int heightSW = interpolateHeight(heightMap, xFine + halfNegX, yFine + halfNegY);
    int halfPosX = sizeX / 2;
    int halfNegY2 = -sizeY / 2;
    int heightSE = interpolateHeight(heightMap, xFine + halfPosX, yFine + halfNegY2);
    int halfNegX2 = -sizeX / 2;
    int halfPosY = sizeY / 2;
    int heightNW = interpolateHeight(heightMap, xFine + halfNegX2, yFine + halfPosY);
    int halfPosX2 = sizeX / 2;
    int halfPosY2 = sizeY / 2;
    int heightNE = interpolateHeight(heightMap, xFine + halfPosX2, yFine + halfPosY2);
    int minSouth = heightSW < heightSE ? heightSW : heightSE;
    int minNorth = heightNW < heightNE ? heightNW : heightNE;
    int minEast = heightSE < heightNE ? heightSE : heightNE;
    int minWest = heightSW < heightNW ? heightSW : heightNW;
    if (sizeY != 0) {
        int pitchAngle = jvm::d2i((std::atan2((double)(minSouth - minNorth), (double)sizeY) * 325.95)) & 0x7FF;
        if (pitchAngle != 0) {
            rotateX(pitchAngle);
        }
    }
    if (sizeX != 0) {
        int rollAngle = jvm::d2i((std::atan2((double)(minWest - minEast), (double)sizeX) * 325.95)) & 0x7FF;
        if (rollAngle != 0) {
            rotateZ(rollAngle);
        }
    }
    int avgHeight = heightSW + heightNE;
    if (heightSE + heightNW < avgHeight) {
        avgHeight = heightSE + heightNW;
    }
    avgHeight = (avgHeight >> 1) - height;
    if (avgHeight != 0) {
        translate(0, avgHeight, 0);
    }
}

void Model::updateModel(int pitch, int yaw, int roll, int x, int z) {
}

// static initializers, in Java's textual order
void Model::clinit() {
    pickResults = jvm::JArray<int64_t>(1000);
}

} // namespace rt4
