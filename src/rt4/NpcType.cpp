// rt4/NpcType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- NpcType ---------------------------------------------------------------

jvm::JArray<jint> NpcType::slotCurrentFrames;
jvm::JArray<jvm::Ref<SeqType> > NpcType::slotSeqTypes;
jvm::JArray<jvm::Ref<AnimFrameset> > NpcType::slotCurrentFramesets;
jvm::JArray<jint> NpcType::slotFrameDelays;
jvm::JArray<jint> NpcType::slotDelayClocks;
jvm::JArray<jvm::Ref<AnimFrameset> > NpcType::slotTweenFramesets;
jvm::JArray<jint> NpcType::slotTweenFrames;
jvm::Ref<JagString> NpcType::DEFAULT_NAME;

NpcType::NpcType() {
    this->name = NpcType::DEFAULT_NAME;  // field initializer
    this->ops = jvm::JArray<jvm::Ref<JagString> >(5);  // field initializer
}

NpcType::~NpcType() {
}

// client!me.a (B)Lclient!me;
jvm::Ref<NpcType> NpcType::getMultiNpc() {
    jint varpValue = -1;
    if (this->multiNpcVarbit != -1) {
        varpValue = VarpDomain::getVarbit(this->multiNpcVarbit);
    } else if (this->multiNpcVarp != -1) {
        varpValue = VarpDomain::activeVarps[this->multiNpcVarp];
    }
    if ((varpValue < 0) || (varpValue >= this->multiNpcs.length() - 1) || (this->multiNpcs[varpValue] == -1)) {
        jint defaultNpcId = this->multiNpcs[this->multiNpcs.length() - 1];
        return defaultNpcId == -1 ? jvm::Ref<NpcType>() : NpcTypeList::get(defaultNpcId);
    } else {
        return NpcTypeList::get(this->multiNpcs[varpValue]);
    }
}

// client!me.b (B)Z
jboolean NpcType::isMultiNpcValid() {
    if (this->multiNpcs == nullptr) {
        return true;
    }
    jint varpValue = -1;
    if (this->multiNpcVarbit != -1) {
        varpValue = VarpDomain::getVarbit(this->multiNpcVarbit);
    } else if (this->multiNpcVarp != -1) {
        varpValue = VarpDomain::activeVarps[this->multiNpcVarp];
    }
    if ((varpValue < 0) || (varpValue >= this->multiNpcs.length() - 1) || (this->multiNpcs[varpValue] == -1)) {
        jint defaultNpcId = this->multiNpcs[this->multiNpcs.length() - 1];
        return defaultNpcId != -1;
    } else {
        return true;
    }
}

// client!me.a (I)Z
jboolean NpcType::hasAreaSound() {
    if (this->multiNpcs == nullptr) {
        return (this->idleSound != -1) || (this->walkSound != -1) || (this->runSound != -1);
    }
    for (jint i = 0; i < this->multiNpcs.length(); i++) {
        if (this->multiNpcs[i] != -1) {
            jvm::Ref<NpcType> npcType = NpcTypeList::get(this->multiNpcs[i]);
            if ((npcType->idleSound != -1) || (npcType->walkSound != -1) || (npcType->runSound != -1)) {
                return true;
            }
        }
    }
    return false;
}

// client!me.a (III)I
jint NpcType::getParam(jint paramId, jint defaultValue) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<IntNode> node = jvm::jcast<IntNode>(this->params->get((jlong)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

// client!me.a ([Lclient!ub;IBIIIILclient!tk;ILclient!tk;)Lclient!ak;
jvm::Ref<Model> NpcType::getBodyModel(jvm::JArray<jvm::Ref<SlotAnimation> > seqs, jint tweenFrame1, jint currentFrame1, jint tweenFrame2, jint delayClock2, jint currentFrame2, jvm::Ref<SeqType> primarySeqType, jint delayClock1, jvm::Ref<SeqType> secondarySeqType) {
    if (this->multiNpcs != nullptr) {
        jvm::Ref<NpcType> multiNpc = this->getMultiNpc();
        return multiNpc == nullptr ? jvm::Ref<Model>() : multiNpc->getBodyModel(seqs, tweenFrame1, currentFrame1, tweenFrame2, delayClock2, currentFrame2, primarySeqType, delayClock1, secondarySeqType);
    }
    jvm::Ref<Model> model = jvm::jcast<Model>(NpcTypeList::models->get((jlong)this->id));
    jboolean hasSlotAnim = false;
    jint i = 0;
    jint frame = 0;
    jint tweenFrame = 0;
    jint translateZ = 0;
    jint rotateX = 0;
    jint rotateY = 0;
    jint frameGroupId = 0;
    jint frameDelay = 0;
    jint groupId = 0;
    jint slot = 0;
    jint slotMask = 0;
    if (model == nullptr) {
        hasSlotAnim = false;
        for (jint j = 0; j < this->modelIndices.length(); j++) {
            if (this->modelIndices[j] != -1 && !NpcTypeList::modelsArchive->isFileReady(0, this->modelIndices[j])) {
                hasSlotAnim = true;
            }
        }
        if (hasSlotAnim) {
            return nullptr;
        }
        jvm::JArray<jvm::Ref<RawModel> > rawModels = jvm::JArray<jvm::Ref<RawModel> >(this->modelIndices.length());
        for (jint j = 0; j < this->modelIndices.length(); j++) {
            if (this->modelIndices[j] != -1) {
                rawModels[j] = RawModel::create(NpcTypeList::modelsArchive, this->modelIndices[j]);
                if (this->modeloffsets != nullptr && this->modeloffsets[j] != nullptr && rawModels[j] != nullptr) {
                    rawModels[j]->translate(this->modeloffsets[j][0], this->modeloffsets[j][1], this->modeloffsets[j][2]);
                }
            }
        }
        jvm::Ref<BasType> basType = nullptr;
        if (this->bastypeid != -1) {
            basType = BasTypeList::get(this->bastypeid);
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
                    if (this->modelTransformCache == nullptr) {
                        this->modelTransformCache = jvm::JArray<jvm::JArray<jint> >(basType->modelRotateTranslate.length());
                    }
                    if (this->modelTransformCache[i] == nullptr) {
                        jvm::JArray<jint> matrix = this->modelTransformCache[i] = jvm::JArray<jint>(15);
                        if (rotateX == 0 && rotateY == 0 && frameGroupId == 0) {
                            matrix[13] = -tweenFrame;
                            matrix[14] = -translateZ;
                            matrix[0] = matrix[4] = matrix[8] = 32768;
                            matrix[12] = -frame;
                        } else {
                            frameDelay = MathUtils::cos[rotateX] >> 1;
                            jint sinRX = MathUtils::sin[rotateX] >> 1;
                            jint cosRY = MathUtils::cos[rotateY] >> 1;
                            slot = MathUtils::cos[frameGroupId] >> 1;
                            groupId = MathUtils::sin[rotateY] >> 1;
                            slotMask = MathUtils::sin[frameGroupId] >> 1;
                            matrix[3] = (frameDelay * slotMask + 16384) >> 15;
                            matrix[8] = (frameDelay * cosRY + 16384) >> 15;
                            matrix[5] = -sinRX;
                            jint sinRXsinRZ = (sinRX * slotMask + 16384) >> 15;
                            jint cosRZsinRX = (slot * sinRX + 16384) >> 15;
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
        if (this->recol_s != nullptr) {
            for (i = 0; i < this->recol_s.length(); i++) {
                if ((this->recol_p == nullptr) || (this->recol_p.length() <= i)) {
                    rawModel->recolor(this->recol_s[i], this->recol_d[i]);
                } else {
                    rawModel->recolor(this->recol_s[i], client::npcRecolorPalette[this->recol_p[i] & 0xFF]);
                }
            }
        }
        if (this->retex_s != nullptr) {
            for (i = 0; i < this->retex_s.length(); i++) {
                rawModel->retexture(this->retex_s[i], this->retex_d[i]);
            }
        }
        model = rawModel->createModel(this->ambient + 64, this->contrast + 850, -30, -50, -30);
        if (GlRenderer::enabled) {
            (jvm::jcast<GlModel>(model))->uploadBuffers(false, false, false, false, false, true);
        }
        NpcTypeList::models->put(model, (jlong)this->id);
    }
    hasSlotAnim = false;
    jboolean hasAlphaTransform = false;
    jboolean hasColorTransform = false;
    jboolean hasModelTransform = false;
    i = seqs == nullptr ? 0 : seqs.length();
    for (frame = 0; frame < i; frame++) {
        if (seqs[frame] != nullptr) {
            jvm::Ref<SeqType> slotSeqType = SeqTypeList::get(seqs[frame]->seqId);
            if (slotSeqType->frames != nullptr) {
                NpcType::slotSeqTypes[frame] = slotSeqType;
                rotateX = seqs[frame]->nextFrame;
                hasSlotAnim = true;
                translateZ = seqs[frame]->currentFrame;
                rotateY = slotSeqType->frames[translateZ];
                NpcType::slotCurrentFramesets[frame] = SeqTypeList::getAnimFrameset(jvm::iushr(rotateY, 16));
                rotateY &= 0xFFFF;
                NpcType::slotCurrentFrames[frame] = rotateY;
                if (NpcType::slotCurrentFramesets[frame] != nullptr) {
                    hasColorTransform |= NpcType::slotCurrentFramesets[frame]->isColorTransformed(rotateY);
                    hasAlphaTransform |= NpcType::slotCurrentFramesets[frame]->isAlphaTransformed(rotateY);
                    hasModelTransform |= slotSeqType->hasModelTransforms;
                }
                if ((slotSeqType->tween || SeqType::applyTweening) && rotateX != -1 && slotSeqType->frames.length() > rotateX) {
                    NpcType::slotFrameDelays[frame] = slotSeqType->frameDelay[translateZ];
                    NpcType::slotDelayClocks[frame] = seqs[frame]->delayClock;
                    frameGroupId = slotSeqType->frames[rotateX];
                    NpcType::slotTweenFramesets[frame] = SeqTypeList::getAnimFrameset(jvm::iushr(frameGroupId, 16));
                    frameGroupId &= 0xFFFF;
                    NpcType::slotTweenFrames[frame] = frameGroupId;
                    if (NpcType::slotTweenFramesets[frame] != nullptr) {
                        hasColorTransform |= NpcType::slotTweenFramesets[frame]->isColorTransformed(frameGroupId);
                        hasAlphaTransform |= NpcType::slotTweenFramesets[frame]->isAlphaTransformed(frameGroupId);
                    }
                } else {
                    NpcType::slotFrameDelays[frame] = 0;
                    NpcType::slotDelayClocks[frame] = 0;
                    NpcType::slotTweenFramesets[frame] = nullptr;
                    NpcType::slotTweenFrames[frame] = -1;
                }
            }
        }
    }
    if (!hasSlotAnim && secondarySeqType == nullptr && primarySeqType == nullptr) {
        jvm::Ref<Model> copy = model->copyForEntity(true, true, true);
        if ((this->resizeX != 128) || (this->resizeY != 128)) {
            copy->resize(this->resizeX, this->resizeY, this->resizeX);
        }
        return copy;
    }
    tweenFrame = -1;
    frame = -1;
    translateZ = 0;
    jvm::Ref<AnimFrameset> secondaryFrameset = nullptr;
    jvm::Ref<AnimFrameset> secondaryTweenFrameset = nullptr;
    jint primaryFrame = 0;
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
        if ((secondarySeqType->tween || SeqType::applyTweening) && tweenFrame2 != -1 && secondarySeqType->frames.length() > tweenFrame2) {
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
        if ((primarySeqType->tween || SeqType::applyTweening) && tweenFrame1 != -1 && tweenFrame1 < primarySeqType->frames.length()) {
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
        if (NpcType::slotCurrentFramesets[slot] != nullptr) {
            animated->applyMaskedAnimation(NpcType::slotCurrentFramesets[slot], NpcType::slotCurrentFrames[slot], NpcType::slotTweenFramesets[slot], NpcType::slotTweenFrames[slot], NpcType::slotDelayClocks[slot] - 1, NpcType::slotFrameDelays[slot], slotMask, NpcType::slotSeqTypes[slot]->hasModelTransforms, this->modelTransformCache[slot]);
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
        NpcType::slotCurrentFramesets[slot] = nullptr;
        NpcType::slotTweenFramesets[slot] = nullptr;
        NpcType::slotSeqTypes[slot] = nullptr;
    }
    if ((this->resizeX != 128) || (this->resizeY != 128)) {
        animated->resize(this->resizeX, this->resizeY, this->resizeX);
    }
    return animated;
}

// client!me.a (ILclient!na;Z)Lclient!na;
jvm::Ref<JagString> NpcType::getParam(jint paramId, jvm::Ref<JagString> defaultValue) {
    if (this->params == nullptr) {
        return defaultValue;
    } else {
        jvm::Ref<StringNode> node = jvm::jcast<StringNode>(this->params->get((jlong)paramId));
        return node == nullptr ? defaultValue : node->value;
    }
}

// client!me.a (Lclient!wa;I)V
void NpcType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buffer);
    }
}

// client!me.b (I)V
void NpcType::postDecode() {
}

// client!me.a (Lclient!tk;IIII)Lclient!ak;
jvm::Ref<Model> NpcType::getHeadModel(jvm::Ref<SeqType> seqType, jint tweenFrame, jint currentFrame, jint delayClock) {
    if (this->multiNpcs != nullptr) {
        jvm::Ref<NpcType> multiNpc = this->getMultiNpc();
        return multiNpc == nullptr ? jvm::Ref<Model>() : multiNpc->getHeadModel(seqType, tweenFrame, currentFrame, delayClock);
    } else if (this->headmodels == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<Model> model = jvm::jcast<Model>(NpcTypeList::headModels->get((jlong)this->id));
        if (model == nullptr) {
            jboolean notReady = false;
            for (jint i = 0; i < this->headmodels.length(); i++) {
                if (!NpcTypeList::modelsArchive->isFileReady(0, this->headmodels[i])) {
                    notReady = true;
                }
            }
            if (notReady) {
                return nullptr;
            }
            jvm::JArray<jvm::Ref<RawModel> > rawModels = jvm::JArray<jvm::Ref<RawModel> >(this->headmodels.length());
            for (jint i = 0; i < this->headmodels.length(); i++) {
                rawModels[i] = RawModel::create(NpcTypeList::modelsArchive, this->headmodels[i]);
            }
            jvm::Ref<RawModel> rawModel;
            if (rawModels.length() == 1) {
                rawModel = rawModels[0];
            } else {
                rawModel = jvm::jnew<RawModel>(rawModels, rawModels.length());
            }
            jint i = 0;
            if (this->recol_s != nullptr) {
                for (i = 0; i < this->recol_s.length(); i++) {
                    if ((this->recol_p == nullptr) || (i >= this->recol_p.length())) {
                        rawModel->recolor(this->recol_s[i], this->recol_d[i]);
                    } else {
                        rawModel->recolor(this->recol_s[i], client::npcRecolorPalette[this->recol_p[i] & 0xFF]);
                    }
                }
            }
            if (this->retex_s != nullptr) {
                for (i = 0; i < this->retex_s.length(); i++) {
                    rawModel->retexture(this->retex_s[i], this->retex_d[i]);
                }
            }
            model = rawModel->createModel(64, 768, -50, -10, -50);
            NpcTypeList::headModels->put(model, (jlong)this->id);
        }
        if (seqType != nullptr) {
            model = seqType->animateEntity(model, currentFrame, tweenFrame, delayClock);
        }
        return model;
    }
}

// client!me.a (IILclient!wa;)V
void NpcType::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    jint count = 0;
    jint i = 0;
    if (opcode == 1) {
        count = buffer->g1();
        this->modelIndices = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->modelIndices[i] = buffer->g2();
            if (this->modelIndices[i] == 65535) {
                this->modelIndices[i] = -1;
            }
        }
    } else if (opcode == 2) {
        this->name = buffer->gjstr();
    } else if (opcode == 12) {
        this->size = buffer->g1();
    } else if (opcode >= 30 && opcode < 35) {
        this->ops[opcode - 30] = buffer->gjstr();
        if (this->ops[opcode - 30]->equalsIgnoreCase(LocalizedText::HIDDEN)) {
            this->ops[opcode - 30] = nullptr;
        }
    } else if (opcode == 40) {
        count = buffer->g1();
        this->recol_d = jvm::JArray<jshort>(count);
        this->recol_s = jvm::JArray<jshort>(count);
        for (i = 0; i < count; i++) {
            this->recol_s[i] = (jshort)buffer->g2();
            this->recol_d[i] = (jshort)buffer->g2();
        }
    } else if (opcode == 41) {
        count = buffer->g1();
        this->retex_d = jvm::JArray<jshort>(count);
        this->retex_s = jvm::JArray<jshort>(count);
        for (i = 0; i < count; i++) {
            this->retex_s[i] = (jshort)buffer->g2();
            this->retex_d[i] = (jshort)buffer->g2();
        }
    } else if (opcode == 42) {
        count = buffer->g1();
        this->recol_p = jvm::JArray<jbyte>(count);
        for (i = 0; i < count; i++) {
            this->recol_p[i] = buffer->g1b();
        }
    } else if (opcode == 60) {
        count = buffer->g1();
        this->headmodels = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->headmodels[i] = buffer->g2();
        }
    } else if (opcode == 93) {
        this->minimapdisplay = false;
    } else if (opcode == 95) {
        this->combatLevel = buffer->g2();
    } else if (opcode == 97) {
        this->resizeX = buffer->g2();
    } else if (opcode == 98) {
        this->resizeY = buffer->g2();
    } else if (opcode == 99) {
        this->toprenderpriority = true;
    } else if (opcode == 100) {
        this->ambient = (jint)buffer->g1b();
    } else if (opcode == 101) {
        this->contrast = buffer->g1b() * 5;
    } else if (opcode == 102) {
        this->headicon = buffer->g2();
    } else if (opcode == 103) {
        this->rotationspeed = buffer->g2();
    } else {
        jint j = 0;
        if ((opcode == 106) || (opcode == 118)) {
            this->multiNpcVarbit = buffer->g2();
            count = -1;
            if (this->multiNpcVarbit == 65535) {
                this->multiNpcVarbit = -1;
            }
            this->multiNpcVarp = buffer->g2();
            if (this->multiNpcVarp == 65535) {
                this->multiNpcVarp = -1;
            }
            if (opcode == 118) {
                count = buffer->g2();
                if (count == 65535) {
                    count = -1;
                }
            }
            i = buffer->g1();
            this->multiNpcs = jvm::JArray<jint>(i + 2);
            for (j = 0; j <= i; j++) {
                this->multiNpcs[j] = buffer->g2();
                if (this->multiNpcs[j] == 65535) {
                    this->multiNpcs[j] = -1;
                }
            }
            this->multiNpcs[i + 1] = count;
        } else if (opcode == 107) {
            this->interactive = false;
        } else if (opcode == 109) {
            this->rotationflag = false;
        } else if (opcode == 111) {
            this->hasshadow = false;
        } else if (opcode == 113) {
            this->shadowcolor1 = (jshort)buffer->g2();
            this->shadowcolor2 = (jshort)buffer->g2();
        } else if (opcode == 114) {
            this->shadowcolormodifier1 = buffer->g1b();
            this->shadowcolormodifier2 = buffer->g1b();
        } else if (opcode == 115) {
            buffer->g1();
            buffer->g1();
        } else if (opcode == 119) {
            this->loginscreenproperties = buffer->g1b();
        } else if (opcode == 121) {
            this->modeloffsets = jvm::JArray<jvm::JArray<jint> >(this->modelIndices.length());
            count = buffer->g1();
            for (i = 0; i < count; i++) {
                j = buffer->g1();
                jvm::JArray<jint> tempArray = this->modeloffsets[j] = jvm::JArray<jint>(3);
                tempArray[0] = (jint)buffer->g1b();
                tempArray[1] = (jint)buffer->g1b();
                tempArray[2] = (jint)buffer->g1b();
            }
        } else if (opcode == 122) {
            this->hitBarId = buffer->g2();
        } else if (opcode == 123) {
            this->iconHeight = buffer->g2();
        } else if (opcode == 125) {
            this->spawndirection = buffer->g1b();
        } else if (opcode == 126) {
            this->minimapmarkerobjectentry = buffer->g2();
        } else if (opcode == 127) {
            this->bastypeid = buffer->g2();
        } else if (opcode == 128) {
            buffer->g1();
        } else if (opcode == 134) {
            this->idleSound = buffer->g2();
            if (this->idleSound == 65535) {
                this->idleSound = -1;
            }
            this->crawlSound = buffer->g2();
            if (this->crawlSound == 65535) {
                this->crawlSound = -1;
            }
            this->walkSound = buffer->g2();
            if (this->walkSound == 65535) {
                this->walkSound = -1;
            }
            this->runSound = buffer->g2();
            if (this->runSound == 65535) {
                this->runSound = -1;
            }
            this->soundRadius = buffer->g1();
        } else if (opcode == 135) {
            this->cursor1Op = buffer->g1();
            this->cursor1 = buffer->g2();
        } else if (opcode == 136) {
            this->cursor2Op = buffer->g1();
            this->cursor2 = buffer->g2();
        } else if (opcode == 137) {
            this->attackCursor = buffer->g2();
        } else if (opcode == 249) {
            count = buffer->g1();
            if (this->params == nullptr) {
                i = IntUtils::clp2(count);
                this->params = jvm::jnew<HashTable>(i);
            }
            for (i = 0; i < count; i++) {
                jboolean isString = buffer->g1() == 1;
                jint key = buffer->g3();
                jvm::Ref<Node> value;
                if (isString) {
                    value = jvm::jnew<StringNode>(buffer->gjstr());
                } else {
                    value = jvm::jnew<IntNode>(buffer->g4());
                }
                this->params->put(value, (jlong)key);
            }
        }
    }
}

// static initializers, in Java's textual order
void NpcType::clinit() {
    slotCurrentFrames = jvm::JArray<jint>(14);
    slotSeqTypes = jvm::JArray<jvm::Ref<SeqType> >(14);
    slotCurrentFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotFrameDelays = jvm::JArray<jint>(14);
    slotDelayClocks = jvm::JArray<jint>(14);
    slotTweenFramesets = jvm::JArray<jvm::Ref<AnimFrameset> >(14);
    slotTweenFrames = jvm::JArray<jint>(14);
    DEFAULT_NAME = JagString::parse(jvm::String("null"));
}


} // namespace rt4
