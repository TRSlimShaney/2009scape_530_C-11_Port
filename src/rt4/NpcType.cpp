#include "rt4/NpcType.h"

#include "rt4/AnimFrameset.h"
#include "rt4/BasType.h"
#include "rt4/BasTypeList.h"
#include "rt4/Buffer.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocalizedText.h"
#include "rt4/MathUtils.h"
#include "rt4/Model.h"
#include "rt4/Node.h"
#include "rt4/NpcTypeList.h"
#include "rt4/RawModel.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SlotAnimation.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/StringNode.h"
#include "rt4/VarpDomain.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> NpcType::slotCurrentFrames;
jvm::JArray<jvm::Ref<SeqType> > NpcType::slotSeqTypes;
jvm::JArray<jvm::Ref<AnimFrameset> > NpcType::slotCurrentFramesets;
jvm::JArray<int> NpcType::slotFrameDelays;
jvm::JArray<int> NpcType::slotDelayClocks;
jvm::JArray<jvm::Ref<AnimFrameset> > NpcType::slotTweenFramesets;
jvm::JArray<int> NpcType::slotTweenFrames;
jvm::Ref<JagString> NpcType::DEFAULT_NAME;

NpcType::NpcType() {
    name = DEFAULT_NAME;
    ops = jvm::JArray<jvm::Ref<JagString> >(5);
}

NpcType::~NpcType() {
}

jvm::Ref<NpcType> NpcType::getMultiNpc() {
    int varpValue = -1;
    if (multiNpcVarbit != -1) {
        varpValue = VarpDomain::getVarbit(multiNpcVarbit);
    } else if (multiNpcVarp != -1) {
        varpValue = VarpDomain::activeVarps[multiNpcVarp];
    }
    if ((varpValue < 0) || (varpValue >= multiNpcs.length() - 1) || (multiNpcs[varpValue] == -1)) {
        int defaultNpcId = multiNpcs[multiNpcs.length() - 1];
        return defaultNpcId == -1 ? jvm::Ref<NpcType>() : NpcTypeList::get(defaultNpcId);
    } else {
        return NpcTypeList::get(multiNpcs[varpValue]);
    }
}

bool NpcType::isMultiNpcValid() {
    if (multiNpcs == nullptr) {
        return true;
    }
    int varpValue = -1;
    if (multiNpcVarbit != -1) {
        varpValue = VarpDomain::getVarbit(multiNpcVarbit);
    } else if (multiNpcVarp != -1) {
        varpValue = VarpDomain::activeVarps[multiNpcVarp];
    }
    if ((varpValue < 0) || (varpValue >= multiNpcs.length() - 1) || (multiNpcs[varpValue] == -1)) {
        int defaultNpcId = multiNpcs[multiNpcs.length() - 1];
        return defaultNpcId != -1;
    } else {
        return true;
    }
}

bool NpcType::hasAreaSound() {
    if (multiNpcs == nullptr) {
        return (idleSound != -1) || (walkSound != -1) || (runSound != -1);
    }
    for (int i = 0; i < multiNpcs.length(); i++) {
        if (multiNpcs[i] != -1) {
            jvm::Ref<NpcType> npcType = NpcTypeList::get(multiNpcs[i]);
            if ((npcType->idleSound != -1) || (npcType->walkSound != -1) || (npcType->runSound != -1)) {
                return true;
            }
        }
    }
    return false;
}

int NpcType::getParam(int paramId, int defaultValue) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(params->get((int64_t)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

jvm::Ref<Model> NpcType::getBodyModel(jvm::JArray<jvm::Ref<SlotAnimation> > seqs, int tweenFrame1, int currentFrame1, int tweenFrame2, int delayClock2, int currentFrame2, jvm::Ref<SeqType> primarySeqType, int delayClock1, jvm::Ref<SeqType> secondarySeqType) {
    if (multiNpcs != nullptr) {
        jvm::Ref<NpcType> multiNpc = getMultiNpc();
        return multiNpc == nullptr ? jvm::Ref<Model>() : multiNpc->getBodyModel(seqs, tweenFrame1, currentFrame1, tweenFrame2, delayClock2, currentFrame2, primarySeqType, delayClock1, secondarySeqType);
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(NpcTypeList::models->get((int64_t)id));
    bool hasSlotAnim = false;
    int i = 0;
    int frame = 0;
    int tweenFrame = 0;
    int translateZ = 0;
    int rotateX = 0;
    int rotateY = 0;
    int frameGroupId = 0;
    int frameDelay = 0;
    int groupId = 0;
    int slot = 0;
    int slotMask = 0;
    if (model == nullptr) {
        hasSlotAnim = false;
        for (int j = 0; j < modelIndices.length(); j++) {
            if (modelIndices[j] != -1 && !NpcTypeList::modelsArchive->isFileReady(0, modelIndices[j])) {
                hasSlotAnim = true;
            }
        }
        if (hasSlotAnim) {
            return nullptr;
        }
        jvm::JArray<jvm::Ref<RawModel> > rawModels = jvm::JArray<jvm::Ref<RawModel> >(modelIndices.length());
        for (int j = 0; j < modelIndices.length(); j++) {
            if (modelIndices[j] != -1) {
                rawModels[j] = RawModel::create(NpcTypeList::modelsArchive, modelIndices[j]);
                if (modeloffsets != nullptr && modeloffsets[j] != nullptr && rawModels[j] != nullptr) {
                    rawModels[j]->translate(modeloffsets[j][0], modeloffsets[j][1], modeloffsets[j][2]);
                }
            }
        }
        jvm::Ref<BasType> basType = nullptr;
        if (bastypeid != -1) {
            basType = BasTypeList::get(bastypeid);
        }
        if (basType != nullptr && basType->modelRotateTranslate != nullptr) {
            for (i = 0; i < basType->modelRotateTranslate.length(); i++) {
                if (basType->modelRotateTranslate[i] != nullptr && rawModels.length() > i && rawModels[i] != nullptr) {
                    translateZ = basType->modelRotateTranslate[i][2];
                    rotateX = basType->modelRotateTranslate[i][3];
                    rotateY = basType->modelRotateTranslate[i][4];
                    tweenFrame = basType->modelRotateTranslate[i][1];
                    frameGroupId = basType->modelRotateTranslate[i][5];
                    frame = basType->modelRotateTranslate[i][0];
                    if (modelTransformCache == nullptr) {
                        modelTransformCache = jvm::JArray<jvm::JArray<int> >(basType->modelRotateTranslate.length());
                    }
                    if (modelTransformCache[i] == nullptr) {
                        jvm::JArray<int> matrix = modelTransformCache[i] = jvm::JArray<int>(15);
                        if (rotateX == 0 && rotateY == 0 && frameGroupId == 0) {
                            matrix[13] = -tweenFrame;
                            matrix[14] = -translateZ;
                            matrix[0] = matrix[4] = matrix[8] = 32768;
                            matrix[12] = -frame;
                        } else {
                            frameDelay = MathUtils::cos[rotateX] >> 1;
                            int sinRX = MathUtils::sin[rotateX] >> 1;
                            int cosRY = MathUtils::cos[rotateY] >> 1;
                            slot = MathUtils::cos[frameGroupId] >> 1;
                            groupId = MathUtils::sin[rotateY] >> 1;
                            slotMask = MathUtils::sin[frameGroupId] >> 1;
                            matrix[3] = (frameDelay * slotMask + 16384) >> 15;
                            matrix[8] = (frameDelay * cosRY + 16384) >> 15;
                            matrix[5] = -sinRX;
                            int sinRXsinRZ = (sinRX * slotMask + 16384) >> 15;
                            int cosRZsinRX = (slot * sinRX + 16384) >> 15;
                            matrix[1] = (-slotMask * cosRY + cosRZsinRX * groupId + 16384) >> 15;
                            matrix[2] = (groupId * frameDelay + 16384) >> 15;
                            matrix[6] = (-groupId * slot + sinRXsinRZ * cosRY + 16384) >> 15;
                            matrix[14] = (matrix[8] * -translateZ + -tweenFrame * matrix[5] + matrix[2] * -frame + 16384) >> 15;
                            matrix[4] = (frameDelay * slot + 16384) >> 15;
                            matrix[7] = (-groupId * -slotMask + cosRZsinRX * cosRY + 16384) >> 15;
                            matrix[0] = (groupId * sinRXsinRZ + cosRY * slot + 16384) >> 15;
                            matrix[12] = (matrix[6] * -translateZ + matrix[3] * -tweenFrame + -frame * matrix[0] + 16384) >> 15;
                            matrix[13] = (-translateZ * matrix[7] + -frame * matrix[1] + -tweenFrame * matrix[4] + 16384) >> 15;
                        }
                        matrix[10] = tweenFrame;
                        matrix[9] = frame;
                        matrix[11] = translateZ;
                    }
                    if ((rotateX != 0) || (rotateY != 0) || (frameGroupId != 0)) {
                        rawModels[i]->rotateXYZ(rotateX, rotateY, frameGroupId);
                    }
                    if ((frame != 0) || (tweenFrame != 0) || (translateZ != 0)) {
                        rawModels[i]->translate(frame, tweenFrame, translateZ);
                    }
                }
            }
        }
        jvm::Ref<RawModel> rawModel;
        if (rawModels.length() == 1) {
            rawModel = rawModels[0];
        } else {
            rawModel = jvm::jnew<RawModel>(rawModels, rawModels.length());
        }
        if (recol_s != nullptr) {
            for (i = 0; i < recol_s.length(); i++) {
                if ((recol_p == nullptr) || (recol_p.length() <= i)) {
                    rawModel->recolor(recol_s[i], recol_d[i]);
                } else {
                    rawModel->recolor(recol_s[i], client::npcRecolorPalette[recol_p[i] & 0xFF]);
                }
            }
        }
        if (retex_s != nullptr) {
            for (i = 0; i < retex_s.length(); i++) {
                rawModel->retexture(retex_s[i], retex_d[i]);
            }
        }
        model = rawModel->createModel(ambient + 64, contrast + 850, -30, -50, -30);
        if (GlRenderer::enabled) {
            (jvm::jcast<GlModel>(model))->uploadBuffers(false, false, false, false, false, true);
        }
        NpcTypeList::models->put(model, (int64_t)id);
    }
    hasSlotAnim = false;
    bool hasAlphaTransform = false;
    bool hasColorTransform = false;
    bool hasModelTransform = false;
    i = seqs == nullptr ? 0 : seqs.length();
    for (frame = 0; frame < i; frame++) {
        if (seqs[frame] != nullptr) {
            jvm::Ref<SeqType> slotSeqType = SeqTypeList::get(seqs[frame]->seqId);
            if (slotSeqType->frames != nullptr) {
                slotSeqTypes[frame] = slotSeqType;
                rotateX = seqs[frame]->nextFrame;
                hasSlotAnim = true;
                translateZ = seqs[frame]->currentFrame;
                rotateY = slotSeqType->frames[translateZ];
                slotCurrentFramesets[frame] = SeqTypeList::getAnimFrameset(jvm::iushr(rotateY, 16));
                rotateY &= 0xFFFF;
                slotCurrentFrames[frame] = rotateY;
                if (slotCurrentFramesets[frame] != nullptr) {
                    hasColorTransform |= slotCurrentFramesets[frame]->isColorTransformed(rotateY);
                    hasAlphaTransform |= slotCurrentFramesets[frame]->isAlphaTransformed(rotateY);
                    hasModelTransform |= slotSeqType->hasModelTransforms;
                }
                if (slotSeqType->tweens() && rotateX != -1 && slotSeqType->frames.length() > rotateX) {
                    slotFrameDelays[frame] = slotSeqType->frameDelay[translateZ];
                    slotDelayClocks[frame] = seqs[frame]->delayClock;
                    frameGroupId = slotSeqType->frames[rotateX];
                    slotTweenFramesets[frame] = SeqTypeList::getAnimFrameset(jvm::iushr(frameGroupId, 16));
                    frameGroupId &= 0xFFFF;
                    slotTweenFrames[frame] = frameGroupId;
                    if (slotTweenFramesets[frame] != nullptr) {
                        hasColorTransform |= slotTweenFramesets[frame]->isColorTransformed(frameGroupId);
                        hasAlphaTransform |= slotTweenFramesets[frame]->isAlphaTransformed(frameGroupId);
                    }
                } else {
                    slotFrameDelays[frame] = 0;
                    slotDelayClocks[frame] = 0;
                    slotTweenFramesets[frame] = nullptr;
                    slotTweenFrames[frame] = -1;
                }
            }
        }
    }
    if (!hasSlotAnim && secondarySeqType == nullptr && primarySeqType == nullptr) {
        jvm::Ref<Model> copy = model->copyForEntity(true, true, true);
        if ((resizeX != 128) || (resizeY != 128)) {
            copy->resize(resizeX, resizeY, resizeX);
        }
        return copy;
    }
    tweenFrame = -1;
    frame = -1;
    translateZ = 0;
    jvm::Ref<AnimFrameset> secondaryFrameset = nullptr;
    jvm::Ref<AnimFrameset> secondaryTweenFrameset = nullptr;
    int primaryFrame = 0;
    if (secondarySeqType != nullptr) {
        frame = secondarySeqType->frames[currentFrame2];
        frameGroupId = jvm::iushr(frame, 16);
        frame &= 0xFFFF;
        secondaryFrameset = SeqTypeList::getAnimFrameset(frameGroupId);
        if (secondaryFrameset != nullptr) {
            hasColorTransform |= secondaryFrameset->isColorTransformed(frame);
            hasAlphaTransform |= secondaryFrameset->isAlphaTransformed(frame);
            hasModelTransform |= secondarySeqType->hasModelTransforms;
        }
        if (secondarySeqType->tweens() && tweenFrame2 != -1 && secondarySeqType->frames.length() > tweenFrame2) {
            translateZ = secondarySeqType->frameDelay[currentFrame2];
            tweenFrame = secondarySeqType->frames[tweenFrame2];
            primaryFrame = jvm::iushr(tweenFrame, 16);
            tweenFrame &= 0xFFFF;
            if (frameGroupId == primaryFrame) {
                secondaryTweenFrameset = secondaryFrameset;
            } else {
                secondaryTweenFrameset = SeqTypeList::getAnimFrameset(jvm::iushr(tweenFrame, 16));
            }
            if (secondaryTweenFrameset != nullptr) {
                hasColorTransform |= secondaryTweenFrameset->isColorTransformed(tweenFrame);
                hasAlphaTransform |= secondaryTweenFrameset->isAlphaTransformed(tweenFrame);
            }
        }
    }
    frameGroupId = -1;
    primaryFrame = -1;
    jvm::Ref<AnimFrameset> primaryFrameset = nullptr;
    frameDelay = 0;
    jvm::Ref<AnimFrameset> primaryTweenFrameset = nullptr;
    if (primarySeqType != nullptr) {
        frameGroupId = primarySeqType->frames[currentFrame1];
        groupId = jvm::iushr(frameGroupId, 16);
        frameGroupId &= 0xFFFF;
        primaryFrameset = SeqTypeList::getAnimFrameset(groupId);
        if (primaryFrameset != nullptr) {
            hasColorTransform |= primaryFrameset->isColorTransformed(frameGroupId);
            hasAlphaTransform |= primaryFrameset->isAlphaTransformed(frameGroupId);
            hasModelTransform |= primarySeqType->hasModelTransforms;
        }
        if (primarySeqType->tweens() && tweenFrame1 != -1 && tweenFrame1 < primarySeqType->frames.length()) {
            frameDelay = primarySeqType->frameDelay[currentFrame1];
            primaryFrame = primarySeqType->frames[tweenFrame1];
            slot = jvm::iushr(primaryFrame, 16);
            primaryFrame &= 0xFFFF;
            if (slot == groupId) {
                primaryTweenFrameset = primaryFrameset;
            } else {
                primaryTweenFrameset = SeqTypeList::getAnimFrameset(jvm::iushr(primaryFrame, 16));
            }
            if (primaryTweenFrameset != nullptr) {
                hasColorTransform |= primaryTweenFrameset->isColorTransformed(primaryFrame);
                hasAlphaTransform |= primaryTweenFrameset->isAlphaTransformed(primaryFrame);
            }
        }
    }
    jvm::Ref<Model> animated = model->copyForEntity(!hasAlphaTransform, !hasColorTransform, !hasModelTransform);
    slotMask = 1;
    for (slot = 0; slot < i; slot++) {
        if (slotCurrentFramesets[slot] != nullptr) {
            animated->applyMaskedAnimation(slotCurrentFramesets[slot], slotCurrentFrames[slot], slotTweenFramesets[slot], slotTweenFrames[slot], slotDelayClocks[slot] - 1, slotFrameDelays[slot], slotMask, slotSeqTypes[slot]->hasModelTransforms, modelTransformCache[slot]);
        }
        slotMask <<= 1;
    }
    if (secondaryFrameset != nullptr && primaryFrameset != nullptr) {
        animated->applyDualAnimation(secondaryFrameset, frame, secondaryTweenFrameset, tweenFrame, delayClock2 - 1, translateZ, primaryFrameset, frameGroupId, primaryTweenFrameset, primaryFrame, delayClock1 - 1, frameDelay, secondarySeqType->framegroup, secondarySeqType->hasModelTransforms | primarySeqType->hasModelTransforms);
    } else if (secondaryFrameset != nullptr) {
        animated->applyAnimation(secondaryFrameset, frame, secondaryTweenFrameset, tweenFrame, delayClock2 - 1, translateZ, secondarySeqType->hasModelTransforms);
    } else if (primaryFrameset != nullptr) {
        animated->applyAnimation(primaryFrameset, frameGroupId, primaryTweenFrameset, primaryFrame, delayClock1 - 1, frameDelay, primarySeqType->hasModelTransforms);
    }
    for (slot = 0; slot < i; slot++) {
        slotCurrentFramesets[slot] = nullptr;
        slotTweenFramesets[slot] = nullptr;
        slotSeqTypes[slot] = nullptr;
    }
    if ((resizeX != 128) || (resizeY != 128)) {
        animated->resize(resizeX, resizeY, resizeX);
    }
    return animated;
}

jvm::Ref<JagString> NpcType::getParam(int paramId, jvm::Ref<JagString> defaultValue) {
    if (params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<StringNode> node = jvm::jcast<StringNode>(params->get((int64_t)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

void NpcType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer);
    }
}

void NpcType::postDecode() {
}

jvm::Ref<Model> NpcType::getHeadModel(jvm::Ref<SeqType> seqType, int tweenFrame, int currentFrame, int delayClock) {
    if (multiNpcs != nullptr) {
        jvm::Ref<NpcType> multiNpc = getMultiNpc();
        return multiNpc == nullptr ? jvm::Ref<Model>() : multiNpc->getHeadModel(seqType, tweenFrame, currentFrame, delayClock);
    } else if (headmodels == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<Model> model = jvm::jcast<Model>(NpcTypeList::headModels->get((int64_t)id));
        if (model == nullptr) {
            bool notReady = false;
            for (int i = 0; i < headmodels.length(); i++) {
                if (!NpcTypeList::modelsArchive->isFileReady(0, headmodels[i])) {
                    notReady = true;
                }
            }
            if (notReady) {
                return nullptr;
            }
            jvm::JArray<jvm::Ref<RawModel> > rawModels = jvm::JArray<jvm::Ref<RawModel> >(headmodels.length());
            for (int i = 0; i < headmodels.length(); i++) {
                rawModels[i] = RawModel::create(NpcTypeList::modelsArchive, headmodels[i]);
            }
            jvm::Ref<RawModel> rawModel;
            if (rawModels.length() == 1) {
                rawModel = rawModels[0];
            } else {
                rawModel = jvm::jnew<RawModel>(rawModels, rawModels.length());
            }
            int i = 0;
            if (recol_s != nullptr) {
                for (i = 0; i < recol_s.length(); i++) {
                    if ((recol_p == nullptr) || (i >= recol_p.length())) {
                        rawModel->recolor(recol_s[i], recol_d[i]);
                    } else {
                        rawModel->recolor(recol_s[i], client::npcRecolorPalette[recol_p[i] & 0xFF]);
                    }
                }
            }
            if (retex_s != nullptr) {
                for (i = 0; i < retex_s.length(); i++) {
                    rawModel->retexture(retex_s[i], retex_d[i]);
                }
            }
            model = rawModel->createModel(64, 768, -50, -10, -50);
            NpcTypeList::headModels->put(model, (int64_t)id);
        }
        if (seqType != nullptr) {
            model = seqType->animateEntity(model, currentFrame, tweenFrame, delayClock);
        }
        return model;
    }
}

void NpcType::decode(int opcode, jvm::Ref<Buffer> buffer) {
    int count = 0;
    int i = 0;
    if (opcode == 1) {
        count = buffer->g1();
        modelIndices = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            modelIndices[i] = buffer->g2();
            if (modelIndices[i] == 65535) {
                modelIndices[i] = -1;
            }
        }
    } else if (opcode == 2) {
        name = buffer->gjstr();
    } else if (opcode == 12) {
        size = buffer->g1();
    } else if (opcode >= 30 && opcode < 35) {
        ops[opcode - 30] = buffer->gjstr();
        if (ops[opcode - 30]->equalsIgnoreCase(LocalizedText::HIDDEN)) {
            ops[opcode - 30] = nullptr;
        }
    } else if (opcode == 40) {
        count = buffer->g1();
        recol_d = jvm::JArray<int16_t>(count);
        recol_s = jvm::JArray<int16_t>(count);
        for (i = 0; i < count; i++) {
            recol_s[i] = (int16_t)buffer->g2();
            recol_d[i] = (int16_t)buffer->g2();
        }
    } else if (opcode == 41) {
        count = buffer->g1();
        retex_d = jvm::JArray<int16_t>(count);
        retex_s = jvm::JArray<int16_t>(count);
        for (i = 0; i < count; i++) {
            retex_s[i] = (int16_t)buffer->g2();
            retex_d[i] = (int16_t)buffer->g2();
        }
    } else if (opcode == 42) {
        count = buffer->g1();
        recol_p = jvm::JArray<int8_t>(count);
        for (i = 0; i < count; i++) {
            recol_p[i] = buffer->g1b();
        }
    } else if (opcode == 60) {
        count = buffer->g1();
        headmodels = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            headmodels[i] = buffer->g2();
        }
    } else if (opcode == 93) {
        minimapdisplay = false;
    } else if (opcode == 95) {
        combatLevel = buffer->g2();
    } else if (opcode == 97) {
        resizeX = buffer->g2();
    } else if (opcode == 98) {
        resizeY = buffer->g2();
    } else if (opcode == 99) {
        toprenderpriority = true;
    } else if (opcode == 100) {
        ambient = (int)buffer->g1b();
    } else if (opcode == 101) {
        contrast = buffer->g1b() * 5;
    } else if (opcode == 102) {
        headicon = buffer->g2();
    } else if (opcode == 103) {
        rotationspeed = buffer->g2();
    } else {
        int j = 0;
        if ((opcode == 106) || (opcode == 118)) {
            multiNpcVarbit = buffer->g2();
            count = -1;
            if (multiNpcVarbit == 65535) {
                multiNpcVarbit = -1;
            }
            multiNpcVarp = buffer->g2();
            if (multiNpcVarp == 65535) {
                multiNpcVarp = -1;
            }
            if (opcode == 118) {
                count = buffer->g2();
                if (count == 65535) {
                    count = -1;
                }
            }
            i = buffer->g1();
            multiNpcs = jvm::JArray<int>(i + 2);
            for (j = 0; j <= i; j++) {
                multiNpcs[j] = buffer->g2();
                if (multiNpcs[j] == 65535) {
                    multiNpcs[j] = -1;
                }
            }
            multiNpcs[i + 1] = count;
        } else if (opcode == 107) {
            interactive = false;
        } else if (opcode == 109) {
            rotationflag = false;
        } else if (opcode == 111) {
            hasshadow = false;
        } else if (opcode == 113) {
            shadowcolor1 = (int16_t)buffer->g2();
            shadowcolor2 = (int16_t)buffer->g2();
        } else if (opcode == 114) {
            shadowcolormodifier1 = buffer->g1b();
            shadowcolormodifier2 = buffer->g1b();
        } else if (opcode == 115) {
            buffer->g1();
            buffer->g1();
        } else if (opcode == 119) {
            loginscreenproperties = buffer->g1b();
        } else if (opcode == 121) {
            modeloffsets = jvm::JArray<jvm::JArray<int> >(modelIndices.length());
            count = buffer->g1();
            for (i = 0; i < count; i++) {
                j = buffer->g1();
                jvm::JArray<int> tempArray = modeloffsets[j] = jvm::JArray<int>(3);
                tempArray[0] = (int)buffer->g1b();
                tempArray[1] = (int)buffer->g1b();
                tempArray[2] = (int)buffer->g1b();
            }
        } else if (opcode == 122) {
            hitBarId = buffer->g2();
        } else if (opcode == 123) {
            iconHeight = buffer->g2();
        } else if (opcode == 125) {
            spawndirection = buffer->g1b();
        } else if (opcode == 126) {
            minimapmarkerobjectentry = buffer->g2();
        } else if (opcode == 127) {
            bastypeid = buffer->g2();
        } else if (opcode == 128) {
            buffer->g1();
        } else if (opcode == 134) {
            idleSound = buffer->g2();
            if (idleSound == 65535) {
                idleSound = -1;
            }
            crawlSound = buffer->g2();
            if (crawlSound == 65535) {
                crawlSound = -1;
            }
            walkSound = buffer->g2();
            if (walkSound == 65535) {
                walkSound = -1;
            }
            runSound = buffer->g2();
            if (runSound == 65535) {
                runSound = -1;
            }
            soundRadius = buffer->g1();
        } else if (opcode == 135) {
            cursor1Op = buffer->g1();
            cursor1 = buffer->g2();
        } else if (opcode == 136) {
            cursor2Op = buffer->g1();
            cursor2 = buffer->g2();
        } else if (opcode == 137) {
            attackCursor = buffer->g2();
        } else if (opcode == 249) {
            count = buffer->g1();
            if (params == nullptr) {
                i = IntUtils::clp2(count);
                params = jvm::jnew<HashTable>(i);
            }
            for (i = 0; i < count; i++) {
                bool isString = buffer->g1() == 1;
                int key = buffer->g3();
                jvm::Ref<Node> value;
                if (isString) {
                    value = jvm::jnew<StringNode>(buffer->gjstr());
                } else {
                    value = jvm::jnew<IntNode>(buffer->g4());
                }
                params->put(value, (int64_t)key);
            }
        }
    }
}

// static initializers, in Java's textual order
void NpcType::clinit() {
    slotCurrentFrames = jvm::JArray<int>(14);
    slotSeqTypes = jvm::JArray<jvm::Ref<SeqType> >(14);
    slotCurrentFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotFrameDelays = jvm::JArray<int>(14);
    slotDelayClocks = jvm::JArray<int>(14);
    slotTweenFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotTweenFrames = jvm::JArray<int>(14);
    DEFAULT_NAME = JagString::parse(jvm::String("null"));
}

} // namespace rt4
