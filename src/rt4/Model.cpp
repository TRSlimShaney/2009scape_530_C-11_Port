// rt4/Model.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Model -----------------------------------------------------------------

jvm::JArray<jlong> Model::pickResults;

Model::Model() {
}

Model::~Model() {
}

// client!ak.a ([[III)I
jint Model::interpolateHeight(jvm::JArray<jvm::JArray<jint> > heightMap, jint xFine, jint yFine) {
    jint tileX = xFine >> 7;
    jint tileY = yFine >> 7;
    if ((tileX < 0) || (tileY < 0) || (tileX >= heightMap.length()) || (tileY >= heightMap[0].length())) {
        return 0;
    }
    jint xFrac = xFine & 0x7F;
    jint yFrac = yFine & 0x7F;
    jint nearHeight = (heightMap[tileX][tileY] * (128 - xFrac) + heightMap[tileX + 1][tileY] * xFrac) >> 7;
    jint farHeight = (heightMap[tileX][tileY + 1] * (128 - xFrac) + heightMap[tileX + 1][tileY + 1] * xFrac) >> 7;
    return (nearHeight * (128 - yFrac) + farHeight * yFrac) >> 7;
}

// client!ak.a (Lclient!jm;Lclient!ne;Lclient!ne;II[ZZZI[I)V
void Model::applyAnimationBlend(jvm::Ref<AnimBase> base, jvm::Ref<AnimFrame> frame1, jvm::Ref<AnimFrame> frame2, jint tweenDelta, jint tweenLength, jvm::JArray<jboolean> mask, jboolean maskValue, jboolean applyVertices, jint partMask, jvm::JArray<jint> partLabels) {
    jint idx1 = 0;
    if ((frame2 == nullptr) || (tweenDelta == 0)) {
        for (idx1 = 0; idx1 < frame1->length; idx1++) {
            jshort transformIndex = frame1->indices[idx1];
            if ((mask == nullptr) || (mask[transformIndex] == maskValue) || (base->types[transformIndex] == 0)) {
                jshort prevOriginIndex = frame1->prevOriginIndices[idx1];
                jint partBits = 0;
                if (prevOriginIndex != -1) {
                    partBits = partMask & base->parts[prevOriginIndex];
                    if (partBits == 65535) {
                        this->transformBone(0, base->bones[prevOriginIndex], 0, 0, 0, applyVertices);
                    } else {
                        this->transformMaskedBone(0, base->bones[prevOriginIndex], 0, 0, 0, applyVertices, partBits, partLabels);
                    }
                }
                partBits = partMask & base->parts[transformIndex];
                if (partBits == 65535) {
                    this->transformBone(base->types[transformIndex], base->bones[transformIndex], (jint)frame1->x[idx1], (jint)frame1->y[idx1], (jint)frame1->z[idx1], applyVertices);
                } else {
                    this->transformMaskedBone(base->types[transformIndex], base->bones[transformIndex], (jint)frame1->x[idx1], (jint)frame1->y[idx1], (jint)frame1->z[idx1], applyVertices, partBits, partLabels);
                }
            }
        }
        return;
    }
    idx1 = 0;
    jint idx2 = 0;
    for (jint i = 0; i < base->transforms; i++) {
        jboolean inFrame1 = idx1 < frame1->length && frame1->indices[idx1] == i;
        jboolean inFrame2 = idx2 < frame2->length && frame2->indices[idx2] == i;
        if (inFrame1 || inFrame2) {
            if ((mask == nullptr) || (mask[i] == maskValue) || (base->types[i] == 0)) {
                jshort defaultVal = (jshort)0;
                jint transformType = base->types[i];
                if (transformType == 3) {
                    defaultVal = (jshort)128;
                }
                jshort x1 = 0;
                jshort y1 = 0;
                jshort z1 = 0;
                jshort prevOrigin1 = 0;
                jbyte flags1 = 0;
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
                    prevOrigin1 = (jshort)-1;
                    flags1 = (jbyte)0;
                }
                jshort x2 = 0;
                jshort y2 = 0;
                jshort z2 = 0;
                jshort prevOrigin2 = 0;
                jbyte flags2 = 0;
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
                    prevOrigin2 = (jshort)-1;
                    flags2 = (jbyte)0;
                }
                jint blendX = 0;
                jint blendY = 0;
                jint blendZ = 0;
                jint partBits = 0;
                if (((flags1 & 0x2) != 0) || ((flags2 & 0x1) != 0)) {
                    blendX = (jint)x1;
                    blendY = (jint)y1;
                    blendZ = (jint)z1;
                } else if (transformType == 2) {
                    partBits = (x2 - x1) & 0x7FF;
                    jint deltaY = (y2 - y1) & 0x7FF;
                    jint deltaZ = (z2 - z1) & 0x7FF;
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
                        this->transformBone(0, base->bones[prevOrigin1], 0, 0, 0, applyVertices);
                    } else {
                        this->transformMaskedBone(0, base->bones[prevOrigin1], 0, 0, 0, applyVertices, partBits, partLabels);
                    }
                } else if (prevOrigin2 != -1) {
                    partBits = partMask & base->parts[prevOrigin2];
                    if (partBits == 65535) {
                        this->transformBone(0, base->bones[prevOrigin2], 0, 0, 0, applyVertices);
                    } else {
                        this->transformMaskedBone(0, base->bones[prevOrigin2], 0, 0, 0, applyVertices, partBits, partLabels);
                    }
                }
                partBits = partMask & base->parts[i];
                if (partBits == 65535) {
                    this->transformBone(transformType, base->bones[i], blendX, blendY, blendZ, applyVertices);
                } else {
                    this->transformMaskedBone(transformType, base->bones[i], blendX, blendY, blendZ, applyVertices, partBits, partLabels);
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

// client!ak.a (Lclient!cl;I)V
void Model::applyShadowAnimation(jvm::Ref<AnimFrameset> frameset, jint frameIndex) {
    if ((frameIndex == -1) || !this->hasAnimationBones()) {
        return;
    }
    jvm::Ref<AnimFrame> frame = frameset->frames[frameIndex];
    jvm::Ref<AnimBase> base = frame->base;
    for (jint i = 0; i < frame->length; i++) {
        jshort transformIndex = frame->indices[i];
        if (base->shadow[transformIndex]) {
            if (frame->prevOriginIndices[i] != -1) {
                this->transformShadowBone(0, 0, 0, 0);
            }
            this->transformShadowBone(base->types[transformIndex], (jint)frame->x[i], (jint)frame->y[i], (jint)frame->z[i]);
        }
    }
    this->resetAfterAnimation();
}

// client!ak.a (Lclient!cl;ILclient!cl;IIIZ)V
void Model::applyAnimation(jvm::Ref<AnimFrameset> frameset1, jint frameIndex1, jvm::Ref<AnimFrameset> frameset2, jint frameIndex2, jint tweenDelta, jint tweenLength, jboolean applyVertices) {
    if ((frameIndex1 == -1) || !this->hasAnimationBones()) {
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
    this->applyAnimationBlend(base, frame1, frame2, tweenDelta, tweenLength, nullptr, false, applyVertices, 65535, nullptr);
    this->resetAfterAnimation();
}

// client!ak.a (Lclient!cl;ILclient!cl;IIIIZ[I)V
void Model::applyMaskedAnimation(jvm::Ref<AnimFrameset> frameset1, jint frameIndex1, jvm::Ref<AnimFrameset> frameset2, jint frameIndex2, jint tweenDelta, jint tweenLength, jint partMask, jboolean applyVertices, jvm::JArray<jint> partLabels) {
    if ((frameIndex1 == -1) || !this->hasAnimationBones()) {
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
    this->applyAnimationBlend(base, frame1, frame2, tweenDelta, tweenLength, nullptr, false, applyVertices, partMask, partLabels);
    this->resetAfterAnimation();
}

// client!ak.a (Lclient!cl;ILclient!cl;IIILclient!cl;ILclient!cl;III[ZZ)V
void Model::applyDualAnimation(jvm::Ref<AnimFrameset> frameset1, jint frameIndex1, jvm::Ref<AnimFrameset> tweenFrameset1, jint tweenIndex1, jint tweenDelta1, jint tweenLength1, jvm::Ref<AnimFrameset> frameset2, jint frameIndex2, jvm::Ref<AnimFrameset> tweenFrameset2, jint tweenIndex2, jint tweenDelta2, jint tweenLength2, jvm::JArray<jboolean> mask, jboolean applyVertices) {
    if (frameIndex1 == -1) {
        return;
    }
    if ((mask == nullptr) || (frameIndex2 == -1)) {
        this->applyAnimation(frameset1, frameIndex1, tweenFrameset1, tweenIndex1, tweenDelta1, tweenLength1, applyVertices);
    } else if (this->hasAnimationBones()) {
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
        this->applyAnimationBlend(base, frame1, tweenFrame1, tweenDelta1, tweenLength1, mask, false, applyVertices, 65535, nullptr);
        this->transformBone(0, jvm::JArray<jint>(0), 0, 0, 0, applyVertices);
        this->applyAnimationBlend(base, frame2, tweenFrame2, tweenDelta2, tweenLength2, mask, true, applyVertices, 65535, nullptr);
        this->resetAfterAnimation();
    }
}

// client!ak.a ([[IIIIII)V
void Model::alignToTerrain(jvm::JArray<jvm::JArray<jint> > heightMap, jint xFine, jint height, jint yFine, jint sizeX, jint sizeY) {
    jint halfNegX = -sizeX / 2;
    jint halfNegY = -sizeY / 2;
    jint heightSW = Model::interpolateHeight(heightMap, xFine + halfNegX, yFine + halfNegY);
    jint halfPosX = sizeX / 2;
    jint halfNegY2 = -sizeY / 2;
    jint heightSE = Model::interpolateHeight(heightMap, xFine + halfPosX, yFine + halfNegY2);
    jint halfNegX2 = -sizeX / 2;
    jint halfPosY = sizeY / 2;
    jint heightNW = Model::interpolateHeight(heightMap, xFine + halfNegX2, yFine + halfPosY);
    jint halfPosX2 = sizeX / 2;
    jint halfPosY2 = sizeY / 2;
    jint heightNE = Model::interpolateHeight(heightMap, xFine + halfPosX2, yFine + halfPosY2);
    jint minSouth = heightSW < heightSE ? heightSW : heightSE;
    jint minNorth = heightNW < heightNE ? heightNW : heightNE;
    jint minEast = heightSE < heightNE ? heightSE : heightNE;
    jint minWest = heightSW < heightNW ? heightSW : heightNW;
    if (sizeY != 0) {
        jint pitchAngle = jvm::d2i((std::atan2((jdouble)(minSouth - minNorth), (jdouble)sizeY) * 325.95)) & 0x7FF;
        if (pitchAngle != 0) {
            this->rotateX(pitchAngle);
        }
    }
    if (sizeX != 0) {
        jint rollAngle = jvm::d2i((std::atan2((jdouble)(minWest - minEast), (jdouble)sizeX) * 325.95)) & 0x7FF;
        if (rollAngle != 0) {
            this->rotateZ(rollAngle);
        }
    }
    jint avgHeight = heightSW + heightNE;
    if (heightSE + heightNW < avgHeight) {
        avgHeight = heightSE + heightNW;
    }
    avgHeight = (avgHeight >> 1) - height;
    if (avgHeight != 0) {
        this->translate(0, avgHeight, 0);
    }
}

// client!ak.a (IIIII)V
void Model::updateModel(jint pitch, jint yaw, jint roll, jint x, jint z) {
}

// static initializers, in Java's textual order
void Model::clinit() {
    pickResults = jvm::JArray<jlong>(1000);
}


} // namespace rt4
