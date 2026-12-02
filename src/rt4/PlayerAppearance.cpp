// rt4/PlayerAppearance.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- PlayerAppearance ------------------------------------------------------

jvm::JArray<jvm::JArray<jshort> > PlayerAppearance::GAME0_DESTINATION_BODY_COLORS;
jvm::JArray<jvm::JArray<jshort> > PlayerAppearance::GAME0_DESTINATION_SKIN_COLORS;
jvm::JArray<jshort> PlayerAppearance::GAME0_SOURCE_SKIN_COLORS;
jvm::JArray<jshort> PlayerAppearance::GAME0_SOURCE_BODY_COLORS;
jvm::JArray<jshort> PlayerAppearance::GAME1_SOURCE_SKIN_COLORS;
jvm::JArray<jshort> PlayerAppearance::GAME1_SOURCE_BODY_COLORS;
jvm::JArray<jvm::JArray<jshort> > PlayerAppearance::GAME1_DESTINATION_SKIN_COLORS;
jvm::JArray<jvm::JArray<jshort> > PlayerAppearance::GAME1_DESTINATION_BODY_COLORS;
jvm::JArray<jint> PlayerAppearance::BASE_PART_MAP;
jvm::JArray<jvm::Ref<SeqType> > PlayerAppearance::slotSeqTypes;
jvm::JArray<jint> PlayerAppearance::slotTweenFrames;
jvm::Ref<SoftLruHashTable> PlayerAppearance::bodyModels;
jvm::Ref<SoftLruHashTable> PlayerAppearance::headModels;
jvm::JArray<jint> PlayerAppearance::MALE_FEATURES;
jvm::Ref<PlayerAppearance> PlayerAppearance::DEFAULT;
jvm::JArray<jint> PlayerAppearance::FEMALE_FEATURES;
jvm::JArray<jvm::Ref<AnimFrameset> > PlayerAppearance::slotCurrentFramesets;
jvm::JArray<jint> PlayerAppearance::slotFrameDelays;
jvm::JArray<jvm::Ref<AnimFrameset> > PlayerAppearance::slotTweenFramesets;
jvm::JArray<jint> PlayerAppearance::slotDelayClocks;
jvm::JArray<jint> PlayerAppearance::slotCurrentFrames;
jvm::JArray<jvm::JArray<jshort> > PlayerAppearance::destinationBodyColors;
jvm::JArray<jvm::JArray<jshort> > PlayerAppearance::destinationSkinColors;
jvm::JArray<jshort> PlayerAppearance::sourceBodyColors;
jvm::JArray<jshort> PlayerAppearance::sourceSkinColors;

PlayerAppearance::PlayerAppearance() {
}

PlayerAppearance::~PlayerAppearance() {
}

// client!wk.b (II)V
void PlayerAppearance::clean() {
    PlayerAppearance::bodyModels->clean(5);
    PlayerAppearance::headModels->clean(5);
}

// client!ph.b (B)V
void PlayerAppearance::removeSoft() {
    PlayerAppearance::bodyModels->removeSoft();
    PlayerAppearance::headModels->removeSoft();
}

// client!sj.c (I)V
void PlayerAppearance::clear() {
    PlayerAppearance::bodyModels->clear();
    PlayerAppearance::headModels->clear();
}

// client!q.a (B)I
jint PlayerAppearance::getModelCacheSize() {
    return PlayerAppearance::bodyModels->size();
}

// client!hh.a (IIIILclient!tk;III)Lclient!ak;
jvm::Ref<Model> PlayerAppearance::getPartialHeadModel(jint animFrame, jint hairId, jint jawId, jint nextFrame, jvm::Ref<SeqType> seqType, jint delayDelta, jint beardId) {
    jlong cacheKey = (jlong)jawId | ((jlong)beardId << 16) | ((jlong)hairId << 32);
    jvm::Ref<Model> model = jvm::jcast<Model>(PlayerAppearance::headModels->get(cacheKey));
    if (model == nullptr) {
        jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(3);
        jint modelCount = 0;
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
        for (jint i = 0; i < 5; i++) {
            if (this->colors[i] < PlayerAppearance::destinationBodyColors[i].length()) {
                rawModel->recolor(PlayerAppearance::sourceBodyColors[i], PlayerAppearance::destinationBodyColors[i][this->colors[i]]);
            }
            if (PlayerAppearance::destinationSkinColors[i].length() > this->colors[i]) {
                rawModel->recolor(PlayerAppearance::sourceSkinColors[i], PlayerAppearance::destinationSkinColors[i][this->colors[i]]);
            }
        }
        model = rawModel->createModel(64, 768, -50, -10, -50);
        PlayerAppearance::headModels->put(model, cacheKey);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, animFrame, nextFrame, delayDelta);
    }
    return model;
}

// client!hh.a (I)V
void PlayerAppearance::updateChecksum() {
    jlong previousChecksum = this->checksum;
    this->checksum = INT64_C(-1);
    jvm::JArray<jlong> CRC64_TABLE = Buffer::CRC64_TABLE;
    this->checksum = CRC64_TABLE[(jint)(((jlong)(this->basId >> 8) ^ this->checksum) & INT64_C(255))] ^ (jvm::lushr(this->checksum, 8));
    this->checksum = CRC64_TABLE[(jint)((this->checksum ^ (jlong)this->basId) & INT64_C(255))] ^ (jvm::lushr(this->checksum, 8));
    for (jint body = 0; body < 12; body++) {
        this->checksum = (jvm::lushr(this->checksum, 8)) ^ CRC64_TABLE[(jint)((this->checksum ^ (jlong)(this->identikit[body] >> 24)) & INT64_C(255))];
        this->checksum = (jvm::lushr(this->checksum, 8)) ^ CRC64_TABLE[(jint)((this->checksum ^ (jlong)(this->identikit[body] >> 16)) & INT64_C(255))];
        this->checksum = CRC64_TABLE[(jint)(((jlong)(this->identikit[body] >> 8) ^ this->checksum) & INT64_C(255))] ^ (jvm::lushr(this->checksum, 8));
        this->checksum = (jvm::lushr(this->checksum, 8)) ^ CRC64_TABLE[(jint)((this->checksum ^ (jlong)this->identikit[body]) & INT64_C(255))];
    }
    for (jint color = 0; color < 5; color++) {
        this->checksum = CRC64_TABLE[(jint)(((jlong)this->colors[color] ^ this->checksum) & INT64_C(255))] ^ (jvm::lushr(this->checksum, 8));
    }
    this->checksum = CRC64_TABLE[(jint)(((jlong)(this->gender ? 1 : 0) ^ this->checksum) & INT64_C(255))] ^ (jvm::lushr(this->checksum, 8));
    if (previousChecksum != INT64_C(0) && this->checksum != previousChecksum) {
        PlayerAppearance::bodyModels->remove(previousChecksum);
    }
}

// client!hh.a (ZZ)V
void PlayerAppearance::setGender(jboolean female) {
    this->gender = female;
    this->updateChecksum();
}

// client!hh.a ([IIZI[II)V
void PlayerAppearance::set(jvm::JArray<jint> colors, jint npcId, jboolean female, jvm::JArray<jint> identikit, jint basId) {
    if (basId != this->basId) {
        this->basId = basId;
        this->modelTransformCache = nullptr;
    }
    if (identikit == nullptr) {
        identikit = jvm::JArray<jint>(12);
        for (jint i = 0; i < 8; i++) {
            for (jint id = 0; id < IdkTypeList::count; id++) {
                jvm::Ref<IdkType> type = IdkTypeList::get(id);
                if (type != nullptr && !type->disable && type->feature == (female ? PlayerAppearance::FEMALE_FEATURES[i] : PlayerAppearance::MALE_FEATURES[i])) {
                    identikit[PlayerAppearance::BASE_PART_MAP[i]] = JINT_MIN | id;
                    break;
                }
            }
        }
    }
    this->npcId = npcId;
    this->gender = female;
    this->colors = colors;
    this->identikit = identikit;
    this->updateChecksum();
}

// client!hh.a (IZI)V
void PlayerAppearance::setColor(jint i, jint color) {
    this->colors[i] = color;
    this->updateChecksum();
}

// client!hh.b (I)I
jint PlayerAppearance::getAppearanceHash() {
    return this->npcId == -1 ? (this->identikit[8] << 10) + ((this->colors[0] << 25) + (this->colors[4] << 20)) + (this->identikit[0] << 15) + (this->identikit[11] << 5) + this->identikit[1] : NpcTypeList::get(this->npcId)->id + 305419896;
}

// client!hh.a (III)V
void PlayerAppearance::setIdentikit(jint featureIndex, jint identikit) {
    jint part = PlayerAppearance::BASE_PART_MAP[featureIndex];
    if (0 != this->identikit[part] && IdkTypeList::get(identikit) != nullptr) {
        this->identikit[part] = identikit | JINT_MIN;
        this->updateChecksum();
    }
}

// client!hh.a ([Lclient!ub;ILclient!tk;Lclient!tk;IIIIZII)Lclient!ak;
jvm::Ref<Model> PlayerAppearance::getBodyModel(jvm::JArray<jvm::Ref<SlotAnimation> > slotAnims, jint seqNextFrame, jvm::Ref<SeqType> movementSeq, jvm::Ref<SeqType> seq, jint movementDelayClock, jint seqTweenFrame, jint seqDelayClock, jint seqFrame, jint movementFrame) {
    if (this->npcId != -1) {
        return NpcTypeList::get(this->npcId)->getBodyModel(slotAnims, seqTweenFrame, movementFrame, seqNextFrame, seqDelayClock, seqFrame, movementSeq, movementDelayClock, seq);
    }
    jvm::JArray<jint> activeIdentikit = this->identikit;
    jlong cacheKey = this->checksum;
    if (seq != nullptr && ((seq->mainhand >= 0) || (seq->offhand >= 0))) {
        activeIdentikit = jvm::JArray<jint>(12);
        for (jint i = 0; i < 12; i++) {
            activeIdentikit[i] = this->identikit[i];
        }
        if (seq->mainhand >= 0) {
            if (seq->mainhand == 65535) {
                cacheKey ^= INT64_C(-4294967296);
                activeIdentikit[5] = 0;
            } else {
                activeIdentikit[5] = seq->mainhand | 0x40000000;
                cacheKey ^= (jlong)activeIdentikit[5] << 32;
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
    jvm::Ref<Model> model = jvm::jcast<Model>(PlayerAppearance::bodyModels->get(cacheKey));
    jboolean notReady = false;
    jint translateY = 0;
    jint translateZ = 0;
    jint rotateY = 0;
    jint rotateX = 0;
    jint rotateZ = 0;
    jint cosRotY = 0;
    jint sinRotY = 0;
    jint cosRotZ = 0;
    jint sinRotZ = 0;
    jint intermediate = 0;
    jint translateX = 0;
    if (model == nullptr) {
        notReady = false;
        jint slot = 0;
        for (jint i = 0; i < 12; i++) {
            slot = activeIdentikit[i];
            if ((slot & 0x40000000) == 0) {
                if ((slot & JINT_MIN) != 0 && !IdkTypeList::get(slot & 0x3FFFFFFF)->isBodyModelReady()) {
                    notReady = true;
                }
            } else if (!ObjTypeList::get(slot & 0x3FFFFFFF)->isWearModelReady(this->gender)) {
                notReady = true;
            }
        }
        if (notReady) {
            if (this->prevChecksum != INT64_C(-1)) {
                model = jvm::jcast<Model>(PlayerAppearance::bodyModels->get(this->prevChecksum));
            }
            if (model == nullptr) {
                return nullptr;
            }
        }
        if (model == nullptr) {
            jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(12);
            jint slotIndex = 0;
            for (slot = 0; slot < 12; slot++) {
                slotIndex = activeIdentikit[slot];
                jvm::Ref<RawModel> rawModel;
                if ((slotIndex & 0x40000000) != 0) {
                    rawModel = ObjTypeList::get(slotIndex & 0x3FFFFFFF)->getBodyModel(this->gender);
                    if (rawModel != nullptr) {
                        models[slot] = rawModel;
                    }
                } else if ((JINT_MIN & slotIndex) != 0) {
                    rawModel = IdkTypeList::get(slotIndex & 0x3FFFFFFF)->getBodyModel();
                    if (rawModel != nullptr) {
                        models[slot] = rawModel;
                    }
                }
            }
            jvm::Ref<BasType> basType = nullptr;
            if (this->basId != -1) {
                basType = BasTypeList::get(this->basId);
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
                        if (this->modelTransformCache == nullptr) {
                            this->modelTransformCache = jvm::JArray<jvm::JArray<jint> >(basType->modelRotateTranslate.length());
                        }
                        if (this->modelTransformCache[slotIndex] == nullptr) {
                            jvm::JArray<jint> matrix = this->modelTransformCache[slotIndex] = jvm::JArray<jint>(15);
                            if (rotateY == 0 && rotateX == 0 && rotateZ == 0) {
                                matrix[12] = -translateX;
                                matrix[13] = -translateY;
                                matrix[0] = matrix[4] = matrix[8] = 32768;
                                matrix[14] = -translateZ;
                            } else {
                                cosRotY = MathUtils::cos[rotateY] >> 1;
                                sinRotY = MathUtils::sin[rotateY] >> 1;
                                jint cosRotX = MathUtils::cos[rotateX] >> 1;
                                jint sinRotX = MathUtils::sin[rotateX] >> 1;
                                cosRotZ = MathUtils::cos[rotateZ] >> 1;
                                sinRotZ = MathUtils::sin[rotateZ] >> 1;
                                matrix[4] = (cosRotY * cosRotZ + 16384) >> 15;
                                matrix[5] = -sinRotY;
                                matrix[3] = (sinRotZ * cosRotY + 16384) >> 15;
                                matrix[2] = (cosRotY * sinRotX + 16384) >> 15;
                                matrix[8] = (cosRotX * cosRotY + 16384) >> 15;
                                jint sinZsinY = (sinRotZ * sinRotY + 16384) >> 15;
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
                if (PlayerAppearance::destinationBodyColors[translateX].length() > this->colors[translateX]) {
                    combined->recolor(PlayerAppearance::sourceBodyColors[translateX], PlayerAppearance::destinationBodyColors[translateX][this->colors[translateX]]);
                }
                if (PlayerAppearance::destinationSkinColors[translateX].length() > this->colors[translateX]) {
                    combined->recolor(PlayerAppearance::sourceSkinColors[translateX], PlayerAppearance::destinationSkinColors[translateX][this->colors[translateX]]);
                }
            }
            model = combined->createModel(64, 850, -30, -50, -30);
            if (GlRenderer::enabled) {
                (jvm::jcast<GlModel>(model))->uploadBuffers(false, false, true, false, false, true);
            }
            PlayerAppearance::bodyModels->put(model, cacheKey);
            this->prevChecksum = cacheKey;
        }
    }
    notReady = false;
    jboolean hasAlphaTransform = false;
    translateX = slotAnims == nullptr ? 0 : slotAnims.length();
    jboolean hasColorTransform = false;
    jboolean hasModelTransform = false;
    jint packed = 0;
    for (translateY = 0; translateY < translateX; translateY++) {
        if (slotAnims[translateY] != nullptr) {
            jvm::Ref<SeqType> slotSeqType = SeqTypeList::get(slotAnims[translateY]->seqId);
            if (slotSeqType->frames != nullptr) {
                notReady = true;
                PlayerAppearance::slotSeqTypes[translateY] = slotSeqType;
                rotateY = slotAnims[translateY]->currentFrame;
                rotateX = slotAnims[translateY]->nextFrame;
                rotateZ = slotSeqType->frames[rotateY];
                PlayerAppearance::slotCurrentFramesets[translateY] = SeqTypeList::getAnimFrameset(jvm::iushr(rotateZ, 16));
                rotateZ &= 0xFFFF;
                PlayerAppearance::slotCurrentFrames[translateY] = rotateZ;
                if (PlayerAppearance::slotCurrentFramesets[translateY] != nullptr) {
                    hasColorTransform |= PlayerAppearance::slotCurrentFramesets[translateY]->isColorTransformed(rotateZ);
                    hasAlphaTransform |= PlayerAppearance::slotCurrentFramesets[translateY]->isAlphaTransformed(rotateZ);
                    hasModelTransform |= slotSeqType->hasModelTransforms;
                }
                if ((slotSeqType->tween || SeqType::applyTweening) && rotateX != -1 && rotateX < slotSeqType->frames.length()) {
                    PlayerAppearance::slotFrameDelays[translateY] = slotSeqType->frameDelay[rotateY];
                    PlayerAppearance::slotDelayClocks[translateY] = slotAnims[translateY]->delayClock;
                    packed = slotSeqType->frames[rotateX];
                    PlayerAppearance::slotTweenFramesets[translateY] = SeqTypeList::getAnimFrameset(jvm::iushr(packed, 16));
                    jint tweenFrame = packed & 0xFFFF;
                    PlayerAppearance::slotTweenFrames[translateY] = tweenFrame;
                    if (PlayerAppearance::slotTweenFramesets[translateY] != nullptr) {
                        hasColorTransform |= PlayerAppearance::slotTweenFramesets[translateY]->isColorTransformed(tweenFrame);
                        hasAlphaTransform |= PlayerAppearance::slotTweenFramesets[translateY]->isAlphaTransformed(tweenFrame);
                    }
                } else {
                    PlayerAppearance::slotFrameDelays[translateY] = 0;
                    PlayerAppearance::slotDelayClocks[translateY] = 0;
                    PlayerAppearance::slotTweenFramesets[translateY] = nullptr;
                    PlayerAppearance::slotTweenFrames[translateY] = -1;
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
        if ((seq->tween || SeqType::applyTweening) && seqNextFrame != -1 && seq->frames.length() > seqNextFrame) {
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
        if ((movementSeq->tween || SeqType::applyTweening) && seqTweenFrame != -1 && movementSeq->frames.length() > seqTweenFrame) {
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
        if (PlayerAppearance::slotCurrentFramesets[sinRotZ] != nullptr) {
            animatedModel->applyMaskedAnimation(PlayerAppearance::slotCurrentFramesets[sinRotZ], PlayerAppearance::slotCurrentFrames[sinRotZ], PlayerAppearance::slotTweenFramesets[sinRotZ], PlayerAppearance::slotTweenFrames[sinRotZ], PlayerAppearance::slotDelayClocks[sinRotZ] - 1, PlayerAppearance::slotFrameDelays[sinRotZ], intermediate, PlayerAppearance::slotSeqTypes[sinRotZ]->hasModelTransforms, this->modelTransformCache[sinRotZ]);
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
        PlayerAppearance::slotCurrentFramesets[sinRotZ] = nullptr;
        PlayerAppearance::slotTweenFramesets[sinRotZ] = nullptr;
        PlayerAppearance::slotSeqTypes[sinRotZ] = nullptr;
    }
    return animatedModel;
}

// client!hh.a (IBLclient!tk;II)Lclient!ak;
jvm::Ref<Model> PlayerAppearance::getHeadModel(jint frame, jvm::Ref<SeqType> seqType, jint nextFrame, jint delayDelta) {
    if (this->npcId != -1) {
        return NpcTypeList::get(this->npcId)->getHeadModel(seqType, frame, delayDelta, nextFrame);
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(PlayerAppearance::headModels->get(this->checksum));
    if (model == nullptr) {
        jboolean notReady = false;
        jint slotId = 0;
        for (jint i = 0; i < 12; i++) {
            slotId = this->identikit[i];
            if ((slotId & 0x40000000) == 0) {
                if ((slotId & JINT_MIN) != 0 && !IdkTypeList::get(slotId & 0x3FFFFFFF)->isHeadModelReady()) {
                    notReady = true;
                }
            } else if (!ObjTypeList::get(slotId & 0x3FFFFFFF)->isHeadModelReady(this->gender)) {
                notReady = true;
            }
        }
        if (notReady) {
            return nullptr;
        }
        jvm::JArray<jvm::Ref<RawModel> > models = jvm::JArray<jvm::Ref<RawModel> >(12);
        slotId = 0;
        jint slot = 0;
        for (jint i = 0; i < 12; i++) {
            slot = this->identikit[i];
            jvm::Ref<RawModel> rawModel;
            if ((slot & 0x40000000) != 0) {
                rawModel = ObjTypeList::get(slot & 0x3FFFFFFF)->getHeadModel(this->gender);
                if (rawModel != nullptr) {
                    models[slotId++] = rawModel;
                }
            } else if ((JINT_MIN & slot) != 0) {
                rawModel = IdkTypeList::get(slot & 0x3FFFFFFF)->getHeadModel();
                if (rawModel != nullptr) {
                    models[slotId++] = rawModel;
                }
            }
        }
        jvm::Ref<RawModel> combined = jvm::jnew<RawModel>(models, slotId);
        for (slot = 0; slot < 5; slot++) {
            if (PlayerAppearance::destinationBodyColors[slot].length() > this->colors[slot]) {
                combined->recolor(PlayerAppearance::sourceBodyColors[slot], PlayerAppearance::destinationBodyColors[slot][this->colors[slot]]);
            }
            if (PlayerAppearance::destinationSkinColors[slot].length() > this->colors[slot]) {
                combined->recolor(PlayerAppearance::sourceSkinColors[slot], PlayerAppearance::destinationSkinColors[slot][this->colors[slot]]);
            }
        }
        model = combined->createModel(64, 768, -50, -10, -50);
        PlayerAppearance::headModels->put(model, this->checksum);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, delayDelta, frame, nextFrame);
    }
    return model;
}

// static initializers, in Java's textual order
void PlayerAppearance::clinit() {
    GAME0_DESTINATION_BODY_COLORS = jvm::JArray<jvm::JArray<jshort> >{jvm::JArray<jshort>{(jshort)6798, (jshort)107, (jshort)10283, (jshort)16, (jshort)4797, (jshort)7744, (jshort)5799, (jshort)4634,
        (jshort)(-31839), (jshort)22433, (jshort)2983, (jshort)(-11343), (jshort)8, (jshort)5281, (jshort)10438,
        (jshort)3650, (jshort)(-27322), (jshort)(-21845), (jshort)200, (jshort)571, (jshort)908, (jshort)21830,
        (jshort)28946, (jshort)(-15701), (jshort)(-14010)},
        jvm::JArray<jshort>{(jshort)8741, (jshort)12, (jshort)(-1506), (jshort)(-22374), (jshort)7735, (jshort)8404, (jshort)1701,
        (jshort)(-27106), (jshort)24094, (jshort)10153, (jshort)(-8915), (jshort)4783, (jshort)1341, (jshort)16578,
        (jshort)(-30533), (jshort)25239, (jshort)8, (jshort)5281, (jshort)10438, (jshort)3650, (jshort)(-27322),
        (jshort)(-21845), (jshort)200, (jshort)571, (jshort)908, (jshort)21830, (jshort)28946, (jshort)(-15701),
        (jshort)(-14010)},
        jvm::JArray<jshort>{(jshort)25238, (jshort)8742, (jshort)12, (jshort)(-1506), (jshort)(-22374), (jshort)7735, (jshort)8404,
        (jshort)1701, (jshort)(-27106), (jshort)24094, (jshort)10153, (jshort)(-8915), (jshort)4783, (jshort)1341,
        (jshort)16578, (jshort)(-30533), (jshort)8, (jshort)5281, (jshort)10438, (jshort)3650, (jshort)(-27322),
        (jshort)(-21845), (jshort)200, (jshort)571, (jshort)908, (jshort)21830, (jshort)28946, (jshort)(-15701),
        (jshort)(-14010)},
        jvm::JArray<jshort>{(jshort)4626, (jshort)11146, (jshort)6439, (jshort)12, (jshort)4758, (jshort)10270},
        jvm::JArray<jshort>{(jshort)4550, (jshort)4537, (jshort)5681, (jshort)5673, (jshort)5790, (jshort)6806, (jshort)8076, (jshort)4574}};
    GAME0_DESTINATION_SKIN_COLORS = jvm::JArray<jvm::JArray<jshort> >{jvm::JArray<jshort>{(jshort)6554, (jshort)115, (jshort)10304, (jshort)28, (jshort)5702, (jshort)7756, (jshort)5681, (jshort)4510,
        (jshort)(-31835), (jshort)22437, (jshort)2859, (jshort)(-11339), (jshort)16, (jshort)5157, (jshort)10446,
        (jshort)3658, (jshort)(-27314), (jshort)(-21965), (jshort)472, (jshort)580, (jshort)784, (jshort)21966,
        (jshort)28950, (jshort)(-15697), (jshort)(-14002)},
        jvm::JArray<jshort>{(jshort)9104, (jshort)10275, (jshort)7595, (jshort)3610, (jshort)7975, (jshort)8526, (jshort)918, (jshort)(-26734),
        (jshort)24466, (jshort)10145, (jshort)(-6882), (jshort)5027, (jshort)1457, (jshort)16565, (jshort)(-30545),
        (jshort)25486, (jshort)24, (jshort)5392, (jshort)10429, (jshort)3673, (jshort)(-27335), (jshort)(-21957),
        (jshort)192, (jshort)687, (jshort)412, (jshort)21821, (jshort)28835, (jshort)(-15460), (jshort)(-14019)},
        jvm::JArray<jshort>(0), jvm::JArray<jshort>(0), jvm::JArray<jshort>(0)};
    GAME0_SOURCE_SKIN_COLORS = jvm::JArray<jshort>{(jshort)(-10304), (jshort)9104, (jshort)(-1), (jshort)(-1), (jshort)(-1)};
    GAME0_SOURCE_BODY_COLORS = jvm::JArray<jshort>{(jshort)6798, (jshort)8741, (jshort)25238, (jshort)4626, (jshort)4550};
    GAME1_SOURCE_SKIN_COLORS = jvm::JArray<jshort>{(jshort)(-4160), (jshort)(-4163), (jshort)(-8256), (jshort)(-8259), (jshort)22461};
    GAME1_SOURCE_BODY_COLORS = jvm::JArray<jshort>{(jshort)960, (jshort)957, (jshort)(-21568), (jshort)(-21571), (jshort)22464};
    GAME1_DESTINATION_SKIN_COLORS = jvm::JArray<jvm::JArray<jshort> >{jvm::JArray<jshort>{(jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)4, (jshort)24, (jshort)44, (jshort)64, (jshort)84, (jshort)104, (jshort)304,
        (jshort)678, (jshort)698, (jshort)550, (jshort)934, (jshort)954, (jshort)6448, (jshort)6946, (jshort)6966,
        (jshort)2352, (jshort)2726, (jshort)2746, (jshort)10544, (jshort)10918, (jshort)10938, (jshort)10304,
        (jshort)10550, (jshort)10570, (jshort)14640, (jshort)15014, (jshort)15034, (jshort)19760, (jshort)20134,
        (jshort)20154, (jshort)(-29392), (jshort)(-29018), (jshort)(-28998), (jshort)31024, (jshort)31270, (jshort)31290,
        (jshort)(-24272), (jshort)(-23898), (jshort)(-23878), (jshort)(-19152), (jshort)(-18778), (jshort)(-18758),
        (jshort)(-14032), (jshort)(-13658), (jshort)(-13638), (jshort)(-6864), (jshort)(-6490), (jshort)(-6470),
        (jshort)516, (jshort)536, (jshort)6788, (jshort)6808, (jshort)11012, (jshort)11032, (jshort)14980, (jshort)15000,
        (jshort)21124, (jshort)21144, (jshort)(-28924), (jshort)(-28904), (jshort)(-22012), (jshort)(-21992),
        (jshort)(-12924), (jshort)(-12904)},
        jvm::JArray<jshort>{(jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)10339, (jshort)10574, (jshort)10425, (jshort)10398, (jshort)10345, (jshort)7512,
        (jshort)8507, (jshort)7378, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0},
        jvm::JArray<jshort>{(jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)4, (jshort)24, (jshort)44, (jshort)64, (jshort)84, (jshort)104, (jshort)304,
        (jshort)678, (jshort)698, (jshort)550, (jshort)934, (jshort)954, (jshort)6448, (jshort)6946, (jshort)6966,
        (jshort)2352, (jshort)2726, (jshort)2746, (jshort)10544, (jshort)10918, (jshort)10938, (jshort)10304,
        (jshort)10550, (jshort)10570, (jshort)14640, (jshort)15014, (jshort)15034, (jshort)19760, (jshort)20134,
        (jshort)20154, (jshort)(-29392), (jshort)(-29018), (jshort)(-28998), (jshort)31024, (jshort)31270, (jshort)31290,
        (jshort)(-24272), (jshort)(-23898), (jshort)(-23878), (jshort)(-19152), (jshort)(-18778), (jshort)(-18758),
        (jshort)(-14032), (jshort)(-13658), (jshort)(-13638), (jshort)(-6864), (jshort)(-6490), (jshort)(-6470),
        (jshort)516, (jshort)536, (jshort)6788, (jshort)6808, (jshort)11012, (jshort)11032, (jshort)14980, (jshort)15000,
        (jshort)21124, (jshort)21144, (jshort)(-28924), (jshort)(-28904), (jshort)(-22012), (jshort)(-21992),
        (jshort)(-12924), (jshort)(-12904)},
        jvm::JArray<jshort>{(jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)13753, (jshort)13737, (jshort)13719, (jshort)13883, (jshort)13863, (jshort)13974,
        (jshort)19643, (jshort)18601, (jshort)16532, (jshort)23993, (jshort)25121, (jshort)24980, (jshort)26944,
        (jshort)26921, (jshort)24854, (jshort)27191, (jshort)27171, (jshort)26130, (jshort)26941, (jshort)28696,
        (jshort)30100, (jshort)12477, (jshort)10407, (jshort)10388, (jshort)10685, (jshort)10665, (jshort)10646,
        (jshort)6711, (jshort)6693, (jshort)6674, (jshort)6965, (jshort)7073, (jshort)7056, (jshort)2361, (jshort)4387,
        (jshort)3346, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0},
        jvm::JArray<jshort>{(jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)4, (jshort)24, (jshort)44, (jshort)64, (jshort)84, (jshort)104, (jshort)304,
        (jshort)678, (jshort)698, (jshort)550, (jshort)934, (jshort)954, (jshort)6448, (jshort)6946, (jshort)6966,
        (jshort)2352, (jshort)2726, (jshort)2746, (jshort)10544, (jshort)10918, (jshort)10938, (jshort)10304,
        (jshort)10550, (jshort)10570, (jshort)14640, (jshort)15014, (jshort)15034, (jshort)19760, (jshort)20134,
        (jshort)20154, (jshort)(-29392), (jshort)(-29018), (jshort)(-28998), (jshort)31024, (jshort)31270, (jshort)31290,
        (jshort)(-24272), (jshort)(-23898), (jshort)(-23878), (jshort)(-19152), (jshort)(-18778), (jshort)(-18758),
        (jshort)(-14032), (jshort)(-13658), (jshort)(-13638), (jshort)(-6864), (jshort)(-6490), (jshort)(-6470),
        (jshort)516, (jshort)536, (jshort)6788, (jshort)6808, (jshort)11012, (jshort)11032, (jshort)14980, (jshort)15000,
        (jshort)21124, (jshort)21144, (jshort)(-28924), (jshort)(-28904), (jshort)(-22012), (jshort)(-21992),
        (jshort)(-12924), (jshort)(-12904)}};
    GAME1_DESTINATION_BODY_COLORS = jvm::JArray<jvm::JArray<jshort> >{jvm::JArray<jshort>{(jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898)},
        jvm::JArray<jshort>{(jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10347, (jshort)10582, (jshort)10429, (jshort)10407, (jshort)10359, (jshort)8414, (jshort)9540,
        (jshort)10456, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0},
        jvm::JArray<jshort>{(jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898)},
        jvm::JArray<jshort>{(jshort)4300, (jshort)3294, (jshort)3303, (jshort)3264, (jshort)4506, (jshort)4382, (jshort)4387, (jshort)5293,
        (jshort)7622, (jshort)7384, (jshort)8412, (jshort)7496, (jshort)86, (jshort)123, (jshort)111, (jshort)99,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)10, (jshort)30,
        (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704, (jshort)556,
        (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732, (jshort)2752,
        (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576, (jshort)14646,
        (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386), (jshort)(-29012),
        (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892), (jshort)(-23872),
        (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652), (jshort)(-13632),
        (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794, (jshort)6814,
        (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150, (jshort)(-28918),
        (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898), (jshort)10,
        (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704, (jshort)556,
        (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732, (jshort)2752,
        (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576, (jshort)14646,
        (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386), (jshort)(-29012),
        (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892), (jshort)(-23872),
        (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652), (jshort)(-13632),
        (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794, (jshort)6814,
        (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150, (jshort)(-28918),
        (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898), (jshort)13766,
        (jshort)13745, (jshort)13726, (jshort)13890, (jshort)13743, (jshort)13852, (jshort)17602, (jshort)18605,
        (jshort)21660, (jshort)24000, (jshort)24997, (jshort)24088, (jshort)27972, (jshort)25903, (jshort)26904,
        (jshort)27193, (jshort)27175, (jshort)27156, (jshort)30020, (jshort)28975, (jshort)29976, (jshort)12482,
        (jshort)13485, (jshort)10392, (jshort)10692, (jshort)10669, (jshort)10776, (jshort)6717, (jshort)6695,
        (jshort)7830, (jshort)6971, (jshort)6951, (jshort)5910, (jshort)3389, (jshort)3369, (jshort)3356, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0,
        (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0, (jshort)0},
        jvm::JArray<jshort>{(jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898),
        (jshort)10, (jshort)30, (jshort)50, (jshort)70, (jshort)90, (jshort)110, (jshort)310, (jshort)684, (jshort)704,
        (jshort)556, (jshort)940, (jshort)960, (jshort)6454, (jshort)6952, (jshort)6972, (jshort)2358, (jshort)2732,
        (jshort)2752, (jshort)10550, (jshort)10924, (jshort)10944, (jshort)10310, (jshort)10556, (jshort)10576,
        (jshort)14646, (jshort)15020, (jshort)15040, (jshort)19766, (jshort)20140, (jshort)20160, (jshort)(-29386),
        (jshort)(-29012), (jshort)(-28992), (jshort)31030, (jshort)31276, (jshort)31296, (jshort)(-24266), (jshort)(-23892),
        (jshort)(-23872), (jshort)(-19146), (jshort)(-18772), (jshort)(-18752), (jshort)(-14026), (jshort)(-13652),
        (jshort)(-13632), (jshort)(-6858), (jshort)(-6484), (jshort)(-6464), (jshort)522, (jshort)542, (jshort)6794,
        (jshort)6814, (jshort)11018, (jshort)11038, (jshort)14986, (jshort)15006, (jshort)21130, (jshort)21150,
        (jshort)(-28918), (jshort)(-28898), (jshort)(-22006), (jshort)(-21986), (jshort)(-12918), (jshort)(-12898)}};
    BASE_PART_MAP = jvm::JArray<jint>{8, 11, 4, 6, 9, 7, 10, 0};
    slotSeqTypes = jvm::JArray<jvm::Ref<SeqType> >(14);
    slotTweenFrames = jvm::JArray<jint>(14);
    bodyModels = jvm::jnew<SoftLruHashTable>(260);
    headModels = jvm::jnew<SoftLruHashTable>(5);
    MALE_FEATURES = jvm::JArray<jint>{0, 1, 2, 3, 4, 5, 6, 14};
    DEFAULT = jvm::jnew<PlayerAppearance>();
    FEMALE_FEATURES = jvm::JArray<jint>{7, 8, 9, 10, 11, 12, 13, 15};
    slotCurrentFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotFrameDelays = jvm::JArray<jint>(14);
    slotTweenFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotDelayClocks = jvm::JArray<jint>(14);
    slotCurrentFrames = jvm::JArray<jint>(14);
}


} // namespace rt4
