#include "rt4/PlayerAppearance.h"

#include "rt4/AnimFrameset.h"
#include "rt4/BasType.h"
#include "rt4/BasTypeList.h"
#include "rt4/Buffer.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/IdkType.h"
#include "rt4/IdkTypeList.h"
#include "rt4/MathUtils.h"
#include "rt4/Model.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/RawModel.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SlotAnimation.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<int16_t> > PlayerAppearance::GAME0_DESTINATION_BODY_COLORS;
jvm::JArray<jvm::JArray<int16_t> > PlayerAppearance::GAME0_DESTINATION_SKIN_COLORS;
jvm::JArray<int16_t> PlayerAppearance::GAME0_SOURCE_SKIN_COLORS;
jvm::JArray<int16_t> PlayerAppearance::GAME0_SOURCE_BODY_COLORS;
jvm::JArray<int16_t> PlayerAppearance::GAME1_SOURCE_SKIN_COLORS;
jvm::JArray<int16_t> PlayerAppearance::GAME1_SOURCE_BODY_COLORS;
jvm::JArray<jvm::JArray<int16_t> > PlayerAppearance::GAME1_DESTINATION_SKIN_COLORS;
jvm::JArray<jvm::JArray<int16_t> > PlayerAppearance::GAME1_DESTINATION_BODY_COLORS;
jvm::JArray<int> PlayerAppearance::BASE_PART_MAP;
jvm::JArray<jvm::Ref<SeqType> > PlayerAppearance::slotSeqTypes;
jvm::JArray<int> PlayerAppearance::slotTweenFrames;
jvm::Ref<SoftLruHashTable> PlayerAppearance::bodyModels;
jvm::Ref<SoftLruHashTable> PlayerAppearance::headModels;
jvm::JArray<int> PlayerAppearance::MALE_FEATURES;
jvm::Ref<PlayerAppearance> PlayerAppearance::DEFAULT;
jvm::JArray<int> PlayerAppearance::FEMALE_FEATURES;
jvm::JArray<jvm::Ref<AnimFrameset> > PlayerAppearance::slotCurrentFramesets;
jvm::JArray<int> PlayerAppearance::slotFrameDelays;
jvm::JArray<jvm::Ref<AnimFrameset> > PlayerAppearance::slotTweenFramesets;
jvm::JArray<int> PlayerAppearance::slotDelayClocks;
jvm::JArray<int> PlayerAppearance::slotCurrentFrames;
jvm::JArray<jvm::JArray<int16_t> > PlayerAppearance::destinationBodyColors;
jvm::JArray<jvm::JArray<int16_t> > PlayerAppearance::destinationSkinColors;
jvm::JArray<int16_t> PlayerAppearance::sourceBodyColors;
jvm::JArray<int16_t> PlayerAppearance::sourceSkinColors;

PlayerAppearance::PlayerAppearance() {
}

PlayerAppearance::~PlayerAppearance() {
}

void PlayerAppearance::clean() {
    bodyModels->clean(5);
    headModels->clean(5);
}

void PlayerAppearance::removeSoft() {
    bodyModels->removeSoft();
    headModels->removeSoft();
}

void PlayerAppearance::clear() {
    bodyModels->clear();
    headModels->clear();
}

int PlayerAppearance::getModelCacheSize() {
    return bodyModels->size();
}

jvm::Ref<Model> PlayerAppearance::getPartialHeadModel(int animFrame, int hairId, int jawId, int nextFrame, jvm::Ref<SeqType> seqType, int delayDelta, int beardId) {
    int64_t cacheKey = (int64_t)jawId | ((int64_t)beardId << 16) | ((int64_t)hairId << 32);
    jvm::Ref<Model> model = jvm::jcast<Model>(headModels->get(cacheKey));
    if (model == nullptr) {
        jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(3);
        int modelCount = 0;
        if (!IdkTypeList::get(jawId)->isHeadModelReady() || !IdkTypeList::get(beardId)->isHeadModelReady() || !IdkTypeList::get(hairId)->isHeadModelReady()) {
            return nullptr;
        }
        jvm::Ref<RawModel> rawModel = IdkTypeList::get(jawId)->getHeadModel();
        if (rawModel != nullptr) {
            modelCount++;
            models[0] = rawModel;
        }
        rawModel = IdkTypeList::get(beardId)->getHeadModel();
        if (rawModel != nullptr) {
            models[modelCount++] = rawModel;
        }
        rawModel = IdkTypeList::get(hairId)->getHeadModel();
        if (rawModel != nullptr) {
            models[modelCount++] = rawModel;
        }
        rawModel = jvm::jnew<RawModel>(models, modelCount);
        for (int i = 0; i < 5; i++) {
            if (colors[i] < destinationBodyColors[i].length()) {
                rawModel->recolor(sourceBodyColors[i], destinationBodyColors[i][colors[i]]);
            }
            if (destinationSkinColors[i].length() > colors[i]) {
                rawModel->recolor(sourceSkinColors[i], destinationSkinColors[i][colors[i]]);
            }
        }
        model = rawModel->createModel(64, 768, -50, -10, -50);
        headModels->put(model, cacheKey);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, animFrame, nextFrame, delayDelta);
    }
    return model;
}

void PlayerAppearance::updateChecksum() {
    int64_t previousChecksum = checksum;
    checksum = INT64_C(-1);
    jvm::JArray<int64_t> CRC64_TABLE = Buffer::CRC64_TABLE;
    checksum = CRC64_TABLE[(int)(((int64_t)(basId >> 8) ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    checksum = CRC64_TABLE[(int)((checksum ^ (int64_t)basId) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    for (int body = 0; body < 12; body++) {
        checksum = (jvm::lushr(checksum, 8)) ^ CRC64_TABLE[(int)((checksum ^ (int64_t)(identikit[body] >> 24)) & INT64_C(255))];
        checksum = (jvm::lushr(checksum, 8)) ^ CRC64_TABLE[(int)((checksum ^ (int64_t)(identikit[body] >> 16)) & INT64_C(255))];
        checksum = CRC64_TABLE[(int)(((int64_t)(identikit[body] >> 8) ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
        checksum = (jvm::lushr(checksum, 8)) ^ CRC64_TABLE[(int)((checksum ^ (int64_t)identikit[body]) & INT64_C(255))];
    }
    for (int color = 0; color < 5; color++) {
        checksum = CRC64_TABLE[(int)(((int64_t)colors[color] ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    }
    checksum = CRC64_TABLE[(int)(((int64_t)(gender ? 1 : 0) ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    if (previousChecksum != INT64_C(0) && checksum != previousChecksum) {
        bodyModels->remove(previousChecksum);
    }
}

void PlayerAppearance::setGender(bool female) {
    gender = female;
    updateChecksum();
}

void PlayerAppearance::set(jvm::JArray<int> colors, int npcId, bool female, jvm::JArray<int> identikit, int basId) {
    if (basId != this->basId) {
        this->basId = basId;
        modelTransformCache = nullptr;
    }
    if (identikit == nullptr) {
        identikit = jvm::JArray<int>(12);
        for (int i = 0; i < 8; i++) {
            for (int id = 0; id < IdkTypeList::count; id++) {
                jvm::Ref<IdkType> type = IdkTypeList::get(id);
                if (type != nullptr && !type->disable && type->feature == (female ? FEMALE_FEATURES[i] : MALE_FEATURES[i])) {
                    identikit[BASE_PART_MAP[i]] = INT32_MIN | id;
                    break;
                }
            }
        }
    }
    this->npcId = npcId;
    gender = female;
    this->colors = colors;
    this->identikit = identikit;
    updateChecksum();
}

void PlayerAppearance::setColor(int i, int color) {
    colors[i] = color;
    updateChecksum();
}

int PlayerAppearance::getAppearanceHash() {
    return npcId == -1 ? (identikit[8] << 10) + ((colors[0] << 25) + (colors[4] << 20)) + (identikit[0] << 15) + (identikit[11] << 5) + identikit[1] : NpcTypeList::get(npcId)->id + 305419896;
}

void PlayerAppearance::setIdentikit(int featureIndex, int identikit) {
    int part = BASE_PART_MAP[featureIndex];
    if (0 != this->identikit[part] && IdkTypeList::get(identikit) != nullptr) {
        this->identikit[part] = identikit | INT32_MIN;
        updateChecksum();
    }
}

jvm::Ref<Model> PlayerAppearance::getBodyModel(jvm::JArray<jvm::Ref<SlotAnimation> > slotAnims, int seqNextFrame, jvm::Ref<SeqType> movementSeq, jvm::Ref<SeqType> seq, int movementDelayClock, int seqTweenFrame, int seqDelayClock, int seqFrame, int movementFrame) {
    if (npcId != -1) {
        return NpcTypeList::get(npcId)->getBodyModel(slotAnims, seqTweenFrame, movementFrame, seqNextFrame, seqDelayClock, seqFrame, movementSeq, movementDelayClock, seq);
    }
    jvm::JArray<int> activeIdentikit = identikit;
    int64_t cacheKey = checksum;
    if (seq != nullptr && ((seq->mainhand >= 0) || (seq->offhand >= 0))) {
        activeIdentikit = jvm::JArray<int>(12);
        for (int i = 0; i < 12; i++) {
            activeIdentikit[i] = identikit[i];
        }
        if (seq->mainhand >= 0) {
            if (seq->mainhand == 65535) {
                cacheKey ^= INT64_C(-4294967296);
                activeIdentikit[5] = 0;
            } else {
                activeIdentikit[5] = seq->mainhand | 0x40000000;
                cacheKey ^= (int64_t)activeIdentikit[5] << 32;
            }
        }
        if (seq->offhand >= 0) {
            if (seq->offhand == 65535) {
                activeIdentikit[3] = 0;
                cacheKey ^= INT64_C(4294967295);
            } else {
                activeIdentikit[3] = seq->offhand | 0x40000000;
                cacheKey ^= activeIdentikit[3];
            }
        }
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(bodyModels->get(cacheKey));
    bool notReady = false;
    int translateY = 0;
    int translateZ = 0;
    int rotateY = 0;
    int rotateX = 0;
    int rotateZ = 0;
    int cosRotY = 0;
    int sinRotY = 0;
    int cosRotZ = 0;
    int sinRotZ = 0;
    int intermediate = 0;
    int translateX = 0;
    if (model == nullptr) {
        notReady = false;
        int slot = 0;
        for (int i = 0; i < 12; i++) {
            slot = activeIdentikit[i];
            if ((slot & 0x40000000) == 0) {
                if ((slot & INT32_MIN) != 0 && !IdkTypeList::get(slot & 0x3FFFFFFF)->isBodyModelReady()) {
                    notReady = true;
                }
            } else if (!ObjTypeList::get(slot & 0x3FFFFFFF)->isWearModelReady(gender)) {
                notReady = true;
            }
        }
        if (notReady) {
            if (prevChecksum != INT64_C(-1)) {
                model = jvm::jcast<Model>(bodyModels->get(prevChecksum));
            }
            if (model == nullptr) {
                return nullptr;
            }
        }
        if (model == nullptr) {
            jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(12);
            int slotIndex = 0;
            for (slot = 0; slot < 12; slot++) {
                slotIndex = activeIdentikit[slot];
                jvm::Ref<RawModel> rawModel;
                if ((slotIndex & 0x40000000) != 0) {
                    rawModel = ObjTypeList::get(slotIndex & 0x3FFFFFFF)->getBodyModel(gender);
                    if (rawModel != nullptr) {
                        models[slot] = rawModel;
                    }
                } else if ((INT32_MIN & slotIndex) != 0) {
                    rawModel = IdkTypeList::get(slotIndex & 0x3FFFFFFF)->getBodyModel();
                    if (rawModel != nullptr) {
                        models[slot] = rawModel;
                    }
                }
            }
            jvm::Ref<BasType> basType = nullptr;
            if (basId != -1) {
                basType = BasTypeList::get(basId);
            }
            if (basType != nullptr && basType->modelRotateTranslate != nullptr) {
                for (slotIndex = 0; slotIndex < basType->modelRotateTranslate.length(); slotIndex++) {
                    if (basType->modelRotateTranslate[slotIndex] != nullptr && models[slotIndex] != nullptr) {
                        translateX = basType->modelRotateTranslate[slotIndex][0];
                        translateY = basType->modelRotateTranslate[slotIndex][1];
                        translateZ = basType->modelRotateTranslate[slotIndex][2];
                        rotateX = basType->modelRotateTranslate[slotIndex][4];
                        rotateY = basType->modelRotateTranslate[slotIndex][3];
                        rotateZ = basType->modelRotateTranslate[slotIndex][5];
                        if (modelTransformCache == nullptr) {
                            modelTransformCache = jvm::JArray<jvm::JArray<int> >(basType->modelRotateTranslate.length());
                        }
                        if (modelTransformCache[slotIndex] == nullptr) {
                            jvm::JArray<int> matrix = modelTransformCache[slotIndex] = jvm::JArray<int>(15);
                            if (rotateY == 0 && rotateX == 0 && rotateZ == 0) {
                                matrix[12] = -translateX;
                                matrix[13] = -translateY;
                                matrix[0] = matrix[4] = matrix[8] = 32768;
                                matrix[14] = -translateZ;
                            } else {
                                cosRotY = MathUtils::cos[rotateY] >> 1;
                                sinRotY = MathUtils::sin[rotateY] >> 1;
                                int cosRotX = MathUtils::cos[rotateX] >> 1;
                                int sinRotX = MathUtils::sin[rotateX] >> 1;
                                cosRotZ = MathUtils::cos[rotateZ] >> 1;
                                sinRotZ = MathUtils::sin[rotateZ] >> 1;
                                matrix[4] = (cosRotY * cosRotZ + 16384) >> 15;
                                matrix[5] = -sinRotY;
                                matrix[3] = (sinRotZ * cosRotY + 16384) >> 15;
                                matrix[2] = (cosRotY * sinRotX + 16384) >> 15;
                                matrix[8] = (cosRotX * cosRotY + 16384) >> 15;
                                int sinZsinY = (sinRotZ * sinRotY + 16384) >> 15;
                                matrix[0] = (sinRotX * sinZsinY + cosRotZ * cosRotX + 16384) >> 15;
                                matrix[14] = (matrix[8] * -translateZ + -translateY * matrix[5] + matrix[2] * -translateX + 16384) >> 15;
                                matrix[6] = (cosRotX * sinZsinY + cosRotZ * -sinRotX + 16384) >> 15;
                                intermediate = (cosRotZ * sinRotY + 16384) >> 15;
                                matrix[7] = (-sinRotZ * -sinRotX + intermediate * cosRotX + 16384) >> 15;
                                matrix[1] = (sinRotX * intermediate + cosRotX * -sinRotZ + 16384) >> 15;
                                matrix[12] = (-translateY * matrix[3] + matrix[0] * -translateX + -translateZ * matrix[6] + 16384) >> 15;
                                matrix[13] = (-translateY * matrix[4] + matrix[1] * -translateX + -translateZ * matrix[7] + 16384) >> 15;
                            }
                            matrix[9] = translateX;
                            matrix[11] = translateZ;
                            matrix[10] = translateY;
                        }
                        if ((rotateY != 0) || (rotateX != 0) || (rotateZ != 0)) {
                            models[slotIndex]->rotateXYZ(rotateY, rotateX, rotateZ);
                        }
                        if ((translateX != 0) || (translateY != 0) || (translateZ != 0)) {
                            models[slotIndex]->translate(translateX, translateY, translateZ);
                        }
                    }
                }
            }
            jvm::Ref<RawModel> combined = jvm::jnew<RawModel>(models, models.length());
            for (translateX = 0; translateX < 5; translateX++) {
                if (destinationBodyColors[translateX].length() > colors[translateX]) {
                    combined->recolor(sourceBodyColors[translateX], destinationBodyColors[translateX][colors[translateX]]);
                }
                if (destinationSkinColors[translateX].length() > colors[translateX]) {
                    combined->recolor(sourceSkinColors[translateX], destinationSkinColors[translateX][colors[translateX]]);
                }
            }
            model = combined->createModel(64, 850, -30, -50, -30);
            if (GlRenderer::enabled) {
                (jvm::jcast<GlModel>(model))->uploadBuffers(false, false, true, false, false, true);
            }
            bodyModels->put(model, cacheKey);
            prevChecksum = cacheKey;
        }
    }
    notReady = false;
    bool hasAlphaTransform = false;
    translateX = slotAnims == nullptr ? 0 : slotAnims.length();
    bool hasColorTransform = false;
    bool hasModelTransform = false;
    int packed = 0;
    for (translateY = 0; translateY < translateX; translateY++) {
        if (slotAnims[translateY] != nullptr) {
            jvm::Ref<SeqType> slotSeqType = SeqTypeList::get(slotAnims[translateY]->seqId);
            if (slotSeqType->frames != nullptr) {
                notReady = true;
                slotSeqTypes[translateY] = slotSeqType;
                rotateY = slotAnims[translateY]->currentFrame;
                rotateX = slotAnims[translateY]->nextFrame;
                rotateZ = slotSeqType->frames[rotateY];
                slotCurrentFramesets[translateY] = SeqTypeList::getAnimFrameset(jvm::iushr(rotateZ, 16));
                rotateZ &= 0xFFFF;
                slotCurrentFrames[translateY] = rotateZ;
                if (slotCurrentFramesets[translateY] != nullptr) {
                    hasColorTransform |= slotCurrentFramesets[translateY]->isColorTransformed(rotateZ);
                    hasAlphaTransform |= slotCurrentFramesets[translateY]->isAlphaTransformed(rotateZ);
                    hasModelTransform |= slotSeqType->hasModelTransforms;
                }
                if (slotSeqType->tweens() && rotateX != -1 && rotateX < slotSeqType->frames.length()) {
                    slotFrameDelays[translateY] = slotSeqType->frameDelay[rotateY];
                    slotDelayClocks[translateY] = slotAnims[translateY]->delayClock;
                    packed = slotSeqType->frames[rotateX];
                    slotTweenFramesets[translateY] = SeqTypeList::getAnimFrameset(jvm::iushr(packed, 16));
                    int tweenFrame = packed & 0xFFFF;
                    slotTweenFrames[translateY] = tweenFrame;
                    if (slotTweenFramesets[translateY] != nullptr) {
                        hasColorTransform |= slotTweenFramesets[translateY]->isColorTransformed(tweenFrame);
                        hasAlphaTransform |= slotTweenFramesets[translateY]->isAlphaTransformed(tweenFrame);
                    }
                } else {
                    slotFrameDelays[translateY] = 0;
                    slotDelayClocks[translateY] = 0;
                    slotTweenFramesets[translateY] = nullptr;
                    slotTweenFrames[translateY] = -1;
                }
            }
        }
    }
    if (!notReady && seq == nullptr && movementSeq == nullptr) {
        return model;
    }
    translateY = -1;
    translateZ = -1;
    rotateY = 0;
    jvm::Ref<AnimFrameset> seqTweenFrameset = nullptr;
    jvm::Ref<AnimFrameset> seqFrameset = nullptr;
    if (seq != nullptr) {
        translateY = seq->frames[seqFrame];
        packed = jvm::iushr(translateY, 16);
        seqFrameset = SeqTypeList::getAnimFrameset(packed);
        translateY &= 0xFFFF;
        if (seqFrameset != nullptr) {
            hasColorTransform |= seqFrameset->isColorTransformed(translateY);
            hasAlphaTransform |= seqFrameset->isAlphaTransformed(translateY);
            hasModelTransform |= seq->hasModelTransforms;
        }
        if (seq->tweens() && seqNextFrame != -1 && seq->frames.length() > seqNextFrame) {
            translateZ = seq->frames[seqNextFrame];
            cosRotY = jvm::iushr(translateZ, 16);
            translateZ &= 0xFFFF;
            rotateY = seq->frameDelay[seqFrame];
            if (packed == cosRotY) {
                seqTweenFrameset = seqFrameset;
            } else {
                seqTweenFrameset = SeqTypeList::getAnimFrameset(jvm::iushr(translateZ, 16));
            }
            if (seqTweenFrameset != nullptr) {
                hasColorTransform |= seqTweenFrameset->isColorTransformed(translateZ);
                hasAlphaTransform |= seqTweenFrameset->isAlphaTransformed(translateZ);
            }
        }
    }
    packed = -1;
    cosRotY = -1;
    jvm::Ref<AnimFrameset> movementFrameset = nullptr;
    jvm::Ref<AnimFrameset> movementTweenFrameset = nullptr;
    sinRotY = 0;
    if (movementSeq != nullptr) {
        packed = movementSeq->frames[movementFrame];
        cosRotZ = jvm::iushr(packed, 16);
        packed &= 0xFFFF;
        movementFrameset = SeqTypeList::getAnimFrameset(cosRotZ);
        if (movementFrameset != nullptr) {
            hasColorTransform |= movementFrameset->isColorTransformed(packed);
            hasAlphaTransform |= movementFrameset->isAlphaTransformed(packed);
            hasModelTransform |= movementSeq->hasModelTransforms;
        }
        if (movementSeq->tweens() && seqTweenFrame != -1 && movementSeq->frames.length() > seqTweenFrame) {
            sinRotY = movementSeq->frameDelay[movementFrame];
            cosRotY = movementSeq->frames[seqTweenFrame];
            sinRotZ = jvm::iushr(cosRotY, 16);
            cosRotY &= 0xFFFF;
            if (cosRotZ == sinRotZ) {
                movementTweenFrameset = movementFrameset;
            } else {
                movementTweenFrameset = SeqTypeList::getAnimFrameset(jvm::iushr(cosRotY, 16));
            }
            if (movementTweenFrameset != nullptr) {
                hasColorTransform |= movementTweenFrameset->isColorTransformed(cosRotY);
                hasAlphaTransform |= movementTweenFrameset->isAlphaTransformed(cosRotY);
            }
        }
    }
    jvm::Ref<Model> animatedModel = model->copyForEntity(!hasAlphaTransform, !hasColorTransform, !hasModelTransform);
    sinRotZ = 0;
    intermediate = 1;
    while (sinRotZ < translateX) {
        if (slotCurrentFramesets[sinRotZ] != nullptr) {
            animatedModel->applyMaskedAnimation(slotCurrentFramesets[sinRotZ], slotCurrentFrames[sinRotZ], slotTweenFramesets[sinRotZ], slotTweenFrames[sinRotZ], slotDelayClocks[sinRotZ] - 1, slotFrameDelays[sinRotZ], intermediate, slotSeqTypes[sinRotZ]->hasModelTransforms, modelTransformCache[sinRotZ]);
        }
        sinRotZ++;
        intermediate <<= 1;
    }
    if (seqFrameset != nullptr && movementFrameset != nullptr) {
        animatedModel->applyDualAnimation(seqFrameset, translateY, seqTweenFrameset, translateZ, seqDelayClock - 1, rotateY, movementFrameset, packed, movementTweenFrameset, cosRotY, movementDelayClock - 1, sinRotY, seq->framegroup, seq->hasModelTransforms | movementSeq->hasModelTransforms);
    } else if (seqFrameset != nullptr) {
        animatedModel->applyAnimation(seqFrameset, translateY, seqTweenFrameset, translateZ, seqDelayClock - 1, rotateY, seq->hasModelTransforms);
    } else if (movementFrameset != nullptr) {
        animatedModel->applyAnimation(movementFrameset, packed, movementTweenFrameset, cosRotY, movementDelayClock - 1, sinRotY, movementSeq->hasModelTransforms);
    }
    for (sinRotZ = 0; sinRotZ < translateX; sinRotZ++) {
        slotCurrentFramesets[sinRotZ] = nullptr;
        slotTweenFramesets[sinRotZ] = nullptr;
        slotSeqTypes[sinRotZ] = nullptr;
    }
    return animatedModel;
}

jvm::Ref<Model> PlayerAppearance::getHeadModel(int frame, jvm::Ref<SeqType> seqType, int nextFrame, int delayDelta) {
    if (npcId != -1) {
        return NpcTypeList::get(npcId)->getHeadModel(seqType, frame, delayDelta, nextFrame);
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(headModels->get(checksum));
    if (model == nullptr) {
        bool notReady = false;
        int slotId = 0;
        for (int i = 0; i < 12; i++) {
            slotId = identikit[i];
            if ((slotId & 0x40000000) == 0) {
                if ((slotId & INT32_MIN) != 0 && !IdkTypeList::get(slotId & 0x3FFFFFFF)->isHeadModelReady()) {
                    notReady = true;
                }
            } else if (!ObjTypeList::get(slotId & 0x3FFFFFFF)->isHeadModelReady(gender)) {
                notReady = true;
            }
        }
        if (notReady) {
            return nullptr;
        }
        jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(12);
        slotId = 0;
        int slot = 0;
        for (int i = 0; i < 12; i++) {
            slot = identikit[i];
            jvm::Ref<RawModel> rawModel;
            if ((slot & 0x40000000) != 0) {
                rawModel = ObjTypeList::get(slot & 0x3FFFFFFF)->getHeadModel(gender);
                if (rawModel != nullptr) {
                    models[slotId++] = rawModel;
                }
            } else if ((INT32_MIN & slot) != 0) {
                rawModel = IdkTypeList::get(slot & 0x3FFFFFFF)->getHeadModel();
                if (rawModel != nullptr) {
                    models[slotId++] = rawModel;
                }
            }
        }
        jvm::Ref<RawModel> combined = jvm::jnew<RawModel>(models, slotId);
        for (slot = 0; slot < 5; slot++) {
            if (destinationBodyColors[slot].length() > colors[slot]) {
                combined->recolor(sourceBodyColors[slot], destinationBodyColors[slot][colors[slot]]);
            }
            if (destinationSkinColors[slot].length() > colors[slot]) {
                combined->recolor(sourceSkinColors[slot], destinationSkinColors[slot][colors[slot]]);
            }
        }
        model = combined->createModel(64, 768, -50, -10, -50);
        headModels->put(model, checksum);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, delayDelta, frame, nextFrame);
    }
    return model;
}

// static initializers, in Java's textual order
void PlayerAppearance::clinit() {
    GAME0_DESTINATION_BODY_COLORS = jvm::JArray<jvm::JArray<int16_t> >{jvm::JArray<int16_t>{(int16_t)6798, (int16_t)107, (int16_t)10283, (int16_t)16, (int16_t)4797, (int16_t)7744, (int16_t)5799, (int16_t)4634,
        (int16_t)(-31839), (int16_t)22433, (int16_t)2983, (int16_t)(-11343), (int16_t)8, (int16_t)5281, (int16_t)10438,
        (int16_t)3650, (int16_t)(-27322), (int16_t)(-21845), (int16_t)200, (int16_t)571, (int16_t)908, (int16_t)21830,
        (int16_t)28946, (int16_t)(-15701), (int16_t)(-14010)},
        jvm::JArray<int16_t>{(int16_t)8741, (int16_t)12, (int16_t)(-1506), (int16_t)(-22374), (int16_t)7735, (int16_t)8404, (int16_t)1701,
        (int16_t)(-27106), (int16_t)24094, (int16_t)10153, (int16_t)(-8915), (int16_t)4783, (int16_t)1341, (int16_t)16578,
        (int16_t)(-30533), (int16_t)25239, (int16_t)8, (int16_t)5281, (int16_t)10438, (int16_t)3650, (int16_t)(-27322),
        (int16_t)(-21845), (int16_t)200, (int16_t)571, (int16_t)908, (int16_t)21830, (int16_t)28946, (int16_t)(-15701),
        (int16_t)(-14010)},
        jvm::JArray<int16_t>{(int16_t)25238, (int16_t)8742, (int16_t)12, (int16_t)(-1506), (int16_t)(-22374), (int16_t)7735, (int16_t)8404,
        (int16_t)1701, (int16_t)(-27106), (int16_t)24094, (int16_t)10153, (int16_t)(-8915), (int16_t)4783, (int16_t)1341,
        (int16_t)16578, (int16_t)(-30533), (int16_t)8, (int16_t)5281, (int16_t)10438, (int16_t)3650, (int16_t)(-27322),
        (int16_t)(-21845), (int16_t)200, (int16_t)571, (int16_t)908, (int16_t)21830, (int16_t)28946, (int16_t)(-15701),
        (int16_t)(-14010)},
        jvm::JArray<int16_t>{(int16_t)4626, (int16_t)11146, (int16_t)6439, (int16_t)12, (int16_t)4758, (int16_t)10270},
        jvm::JArray<int16_t>{(int16_t)4550, (int16_t)4537, (int16_t)5681, (int16_t)5673, (int16_t)5790, (int16_t)6806, (int16_t)8076, (int16_t)4574}};
    GAME0_DESTINATION_SKIN_COLORS = jvm::JArray<jvm::JArray<int16_t> >{jvm::JArray<int16_t>{(int16_t)6554, (int16_t)115, (int16_t)10304, (int16_t)28, (int16_t)5702, (int16_t)7756, (int16_t)5681, (int16_t)4510,
        (int16_t)(-31835), (int16_t)22437, (int16_t)2859, (int16_t)(-11339), (int16_t)16, (int16_t)5157, (int16_t)10446,
        (int16_t)3658, (int16_t)(-27314), (int16_t)(-21965), (int16_t)472, (int16_t)580, (int16_t)784, (int16_t)21966,
        (int16_t)28950, (int16_t)(-15697), (int16_t)(-14002)},
        jvm::JArray<int16_t>{(int16_t)9104, (int16_t)10275, (int16_t)7595, (int16_t)3610, (int16_t)7975, (int16_t)8526, (int16_t)918, (int16_t)(-26734),
        (int16_t)24466, (int16_t)10145, (int16_t)(-6882), (int16_t)5027, (int16_t)1457, (int16_t)16565, (int16_t)(-30545),
        (int16_t)25486, (int16_t)24, (int16_t)5392, (int16_t)10429, (int16_t)3673, (int16_t)(-27335), (int16_t)(-21957),
        (int16_t)192, (int16_t)687, (int16_t)412, (int16_t)21821, (int16_t)28835, (int16_t)(-15460), (int16_t)(-14019)},
        jvm::JArray<int16_t>(0), jvm::JArray<int16_t>(0), jvm::JArray<int16_t>(0)};
    GAME0_SOURCE_SKIN_COLORS = jvm::JArray<int16_t>{(int16_t)(-10304), (int16_t)9104, (int16_t)(-1), (int16_t)(-1), (int16_t)(-1)};
    GAME0_SOURCE_BODY_COLORS = jvm::JArray<int16_t>{(int16_t)6798, (int16_t)8741, (int16_t)25238, (int16_t)4626, (int16_t)4550};
    GAME1_SOURCE_SKIN_COLORS = jvm::JArray<int16_t>{(int16_t)(-4160), (int16_t)(-4163), (int16_t)(-8256), (int16_t)(-8259), (int16_t)22461};
    GAME1_SOURCE_BODY_COLORS = jvm::JArray<int16_t>{(int16_t)960, (int16_t)957, (int16_t)(-21568), (int16_t)(-21571), (int16_t)22464};
    GAME1_DESTINATION_SKIN_COLORS = jvm::JArray<jvm::JArray<int16_t> >{jvm::JArray<int16_t>{(int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)4, (int16_t)24, (int16_t)44, (int16_t)64, (int16_t)84, (int16_t)104, (int16_t)304,
        (int16_t)678, (int16_t)698, (int16_t)550, (int16_t)934, (int16_t)954, (int16_t)6448, (int16_t)6946, (int16_t)6966,
        (int16_t)2352, (int16_t)2726, (int16_t)2746, (int16_t)10544, (int16_t)10918, (int16_t)10938, (int16_t)10304,
        (int16_t)10550, (int16_t)10570, (int16_t)14640, (int16_t)15014, (int16_t)15034, (int16_t)19760, (int16_t)20134,
        (int16_t)20154, (int16_t)(-29392), (int16_t)(-29018), (int16_t)(-28998), (int16_t)31024, (int16_t)31270, (int16_t)31290,
        (int16_t)(-24272), (int16_t)(-23898), (int16_t)(-23878), (int16_t)(-19152), (int16_t)(-18778), (int16_t)(-18758),
        (int16_t)(-14032), (int16_t)(-13658), (int16_t)(-13638), (int16_t)(-6864), (int16_t)(-6490), (int16_t)(-6470),
        (int16_t)516, (int16_t)536, (int16_t)6788, (int16_t)6808, (int16_t)11012, (int16_t)11032, (int16_t)14980, (int16_t)15000,
        (int16_t)21124, (int16_t)21144, (int16_t)(-28924), (int16_t)(-28904), (int16_t)(-22012), (int16_t)(-21992),
        (int16_t)(-12924), (int16_t)(-12904)},
        jvm::JArray<int16_t>{(int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)10339, (int16_t)10574, (int16_t)10425, (int16_t)10398, (int16_t)10345, (int16_t)7512,
        (int16_t)8507, (int16_t)7378, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0},
        jvm::JArray<int16_t>{(int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)4, (int16_t)24, (int16_t)44, (int16_t)64, (int16_t)84, (int16_t)104, (int16_t)304,
        (int16_t)678, (int16_t)698, (int16_t)550, (int16_t)934, (int16_t)954, (int16_t)6448, (int16_t)6946, (int16_t)6966,
        (int16_t)2352, (int16_t)2726, (int16_t)2746, (int16_t)10544, (int16_t)10918, (int16_t)10938, (int16_t)10304,
        (int16_t)10550, (int16_t)10570, (int16_t)14640, (int16_t)15014, (int16_t)15034, (int16_t)19760, (int16_t)20134,
        (int16_t)20154, (int16_t)(-29392), (int16_t)(-29018), (int16_t)(-28998), (int16_t)31024, (int16_t)31270, (int16_t)31290,
        (int16_t)(-24272), (int16_t)(-23898), (int16_t)(-23878), (int16_t)(-19152), (int16_t)(-18778), (int16_t)(-18758),
        (int16_t)(-14032), (int16_t)(-13658), (int16_t)(-13638), (int16_t)(-6864), (int16_t)(-6490), (int16_t)(-6470),
        (int16_t)516, (int16_t)536, (int16_t)6788, (int16_t)6808, (int16_t)11012, (int16_t)11032, (int16_t)14980, (int16_t)15000,
        (int16_t)21124, (int16_t)21144, (int16_t)(-28924), (int16_t)(-28904), (int16_t)(-22012), (int16_t)(-21992),
        (int16_t)(-12924), (int16_t)(-12904)},
        jvm::JArray<int16_t>{(int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)13753, (int16_t)13737, (int16_t)13719, (int16_t)13883, (int16_t)13863, (int16_t)13974,
        (int16_t)19643, (int16_t)18601, (int16_t)16532, (int16_t)23993, (int16_t)25121, (int16_t)24980, (int16_t)26944,
        (int16_t)26921, (int16_t)24854, (int16_t)27191, (int16_t)27171, (int16_t)26130, (int16_t)26941, (int16_t)28696,
        (int16_t)30100, (int16_t)12477, (int16_t)10407, (int16_t)10388, (int16_t)10685, (int16_t)10665, (int16_t)10646,
        (int16_t)6711, (int16_t)6693, (int16_t)6674, (int16_t)6965, (int16_t)7073, (int16_t)7056, (int16_t)2361, (int16_t)4387,
        (int16_t)3346, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0},
        jvm::JArray<int16_t>{(int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)4, (int16_t)24, (int16_t)44, (int16_t)64, (int16_t)84, (int16_t)104, (int16_t)304,
        (int16_t)678, (int16_t)698, (int16_t)550, (int16_t)934, (int16_t)954, (int16_t)6448, (int16_t)6946, (int16_t)6966,
        (int16_t)2352, (int16_t)2726, (int16_t)2746, (int16_t)10544, (int16_t)10918, (int16_t)10938, (int16_t)10304,
        (int16_t)10550, (int16_t)10570, (int16_t)14640, (int16_t)15014, (int16_t)15034, (int16_t)19760, (int16_t)20134,
        (int16_t)20154, (int16_t)(-29392), (int16_t)(-29018), (int16_t)(-28998), (int16_t)31024, (int16_t)31270, (int16_t)31290,
        (int16_t)(-24272), (int16_t)(-23898), (int16_t)(-23878), (int16_t)(-19152), (int16_t)(-18778), (int16_t)(-18758),
        (int16_t)(-14032), (int16_t)(-13658), (int16_t)(-13638), (int16_t)(-6864), (int16_t)(-6490), (int16_t)(-6470),
        (int16_t)516, (int16_t)536, (int16_t)6788, (int16_t)6808, (int16_t)11012, (int16_t)11032, (int16_t)14980, (int16_t)15000,
        (int16_t)21124, (int16_t)21144, (int16_t)(-28924), (int16_t)(-28904), (int16_t)(-22012), (int16_t)(-21992),
        (int16_t)(-12924), (int16_t)(-12904)}};
    GAME1_DESTINATION_BODY_COLORS = jvm::JArray<jvm::JArray<int16_t> >{jvm::JArray<int16_t>{(int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898)},
        jvm::JArray<int16_t>{(int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10347, (int16_t)10582, (int16_t)10429, (int16_t)10407, (int16_t)10359, (int16_t)8414, (int16_t)9540,
        (int16_t)10456, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0},
        jvm::JArray<int16_t>{(int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898)},
        jvm::JArray<int16_t>{(int16_t)4300, (int16_t)3294, (int16_t)3303, (int16_t)3264, (int16_t)4506, (int16_t)4382, (int16_t)4387, (int16_t)5293,
        (int16_t)7622, (int16_t)7384, (int16_t)8412, (int16_t)7496, (int16_t)86, (int16_t)123, (int16_t)111, (int16_t)99,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)10, (int16_t)30,
        (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704, (int16_t)556,
        (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732, (int16_t)2752,
        (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576, (int16_t)14646,
        (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386), (int16_t)(-29012),
        (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892), (int16_t)(-23872),
        (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652), (int16_t)(-13632),
        (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794, (int16_t)6814,
        (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150, (int16_t)(-28918),
        (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898), (int16_t)10,
        (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704, (int16_t)556,
        (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732, (int16_t)2752,
        (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576, (int16_t)14646,
        (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386), (int16_t)(-29012),
        (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892), (int16_t)(-23872),
        (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652), (int16_t)(-13632),
        (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794, (int16_t)6814,
        (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150, (int16_t)(-28918),
        (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898), (int16_t)13766,
        (int16_t)13745, (int16_t)13726, (int16_t)13890, (int16_t)13743, (int16_t)13852, (int16_t)17602, (int16_t)18605,
        (int16_t)21660, (int16_t)24000, (int16_t)24997, (int16_t)24088, (int16_t)27972, (int16_t)25903, (int16_t)26904,
        (int16_t)27193, (int16_t)27175, (int16_t)27156, (int16_t)30020, (int16_t)28975, (int16_t)29976, (int16_t)12482,
        (int16_t)13485, (int16_t)10392, (int16_t)10692, (int16_t)10669, (int16_t)10776, (int16_t)6717, (int16_t)6695,
        (int16_t)7830, (int16_t)6971, (int16_t)6951, (int16_t)5910, (int16_t)3389, (int16_t)3369, (int16_t)3356, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0,
        (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0, (int16_t)0},
        jvm::JArray<int16_t>{(int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898),
        (int16_t)10, (int16_t)30, (int16_t)50, (int16_t)70, (int16_t)90, (int16_t)110, (int16_t)310, (int16_t)684, (int16_t)704,
        (int16_t)556, (int16_t)940, (int16_t)960, (int16_t)6454, (int16_t)6952, (int16_t)6972, (int16_t)2358, (int16_t)2732,
        (int16_t)2752, (int16_t)10550, (int16_t)10924, (int16_t)10944, (int16_t)10310, (int16_t)10556, (int16_t)10576,
        (int16_t)14646, (int16_t)15020, (int16_t)15040, (int16_t)19766, (int16_t)20140, (int16_t)20160, (int16_t)(-29386),
        (int16_t)(-29012), (int16_t)(-28992), (int16_t)31030, (int16_t)31276, (int16_t)31296, (int16_t)(-24266), (int16_t)(-23892),
        (int16_t)(-23872), (int16_t)(-19146), (int16_t)(-18772), (int16_t)(-18752), (int16_t)(-14026), (int16_t)(-13652),
        (int16_t)(-13632), (int16_t)(-6858), (int16_t)(-6484), (int16_t)(-6464), (int16_t)522, (int16_t)542, (int16_t)6794,
        (int16_t)6814, (int16_t)11018, (int16_t)11038, (int16_t)14986, (int16_t)15006, (int16_t)21130, (int16_t)21150,
        (int16_t)(-28918), (int16_t)(-28898), (int16_t)(-22006), (int16_t)(-21986), (int16_t)(-12918), (int16_t)(-12898)}};
    BASE_PART_MAP = jvm::JArray<int>{8, 11, 4, 6, 9, 7, 10, 0};
    slotSeqTypes = jvm::JArray<jvm::Ref<SeqType> >(14);
    slotTweenFrames = jvm::JArray<int>(14);
    bodyModels = jvm::jnew<SoftLruHashTable>(260);
    headModels = jvm::jnew<SoftLruHashTable>(5);
    MALE_FEATURES = jvm::JArray<int>{0, 1, 2, 3, 4, 5, 6, 14};
    DEFAULT = jvm::jnew<PlayerAppearance>();
    FEMALE_FEATURES = jvm::JArray<int>{7, 8, 9, 10, 11, 12, 13, 15};
    slotCurrentFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotFrameDelays = jvm::JArray<int>(14);
    slotTweenFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotDelayClocks = jvm::JArray<int>(14);
    slotCurrentFrames = jvm::JArray<int>(14);
}

} // namespace rt4
