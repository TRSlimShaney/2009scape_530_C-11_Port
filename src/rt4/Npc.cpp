// rt4/Npc.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Npc.h"

#include "rt4/BasType.h"
#include "rt4/GlRenderer.h"
#include "rt4/Model.h"
#include "rt4/NpcType.h"
#include "rt4/ParticleSystem.h"
#include "rt4/PathingEntity.h"
#include "rt4/Preferences.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ShadowModelList.h"
#include "rt4/SlotAnimation.h"
#include "rt4/SoftwareModel.h"
#include "rt4/SpotAnimType.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Npc -------------------------------------------------------------------

Npc::Npc() {
}

Npc::~Npc() {
    Npc::finalize();   // Java ran finalize() when the object became unreachable
}

// client!ij.a (Lclient!km;I)I
jint Npc::getSound(jvm::Ref<Npc> npc) {
    jvm::Ref<NpcType> npcType = npc->type;
    if (npcType->multiNpcs != nullptr) {
        npcType = npcType->getMultiNpc();
        if (npcType == nullptr) {
            return -1;
        }
    }
    jint sound = npcType->walkSound;
    jvm::Ref<BasType> npcBas = npc->getBasType();
    if (npcBas->idleAnimationId == npc->movementSeqId) {
        sound = npcType->idleSound;
    } else if ((npc->movementSeqId == npcBas->runAnimationId) || (npcBas->runFullTurnAnimationId == npc->movementSeqId) || (npc->movementSeqId == npcBas->runCWTurnAnimationId) || (npc->movementSeqId == npcBas->runCCWTurnAnimationId)) {
        sound = npcType->runSound;
    } else if ((npcBas->slowWalkAnimationId == npc->movementSeqId) || (npc->movementSeqId == npcBas->slowWalkFullTurnAnimationId) || (npc->movementSeqId == npcBas->slowWalkCWTurnAnimationId) || (npc->movementSeqId == npcBas->slowWalkCCWTurnAnimationId)) {
        sound = npcType->crawlSound;
    }
    return sound;
}

// client!km.finalize ()V
void Npc::finalize() {
}

// client!km.b ()I
jint Npc::getMinY() {
    return this->minY;
}

// client!km.a (IIIIIIIIJILclient!ga;)V
void Npc::render(jint orientation, jint sinPitch, jint cosPitch, jint sinYaw, jint cosYaw, jint x, jint z, jint y, jlong key, jint bitset, jvm::Ref<ParticleSystem> particles) {
    if (this->type == nullptr) {
        return;
    }
    jvm::Ref<SeqType> seq = this->seqId != -1 && this->seqDelay == 0 ? SeqTypeList::get(this->seqId) : jvm::Ref<SeqType>();
    jvm::Ref<SeqType> movementSeq = (this->movementSeqId == -1) || (this->movementSeqId == this->getBasType()->idleAnimationId && seq != nullptr) ? jvm::Ref<SeqType>() : SeqTypeList::get(this->movementSeqId);
    jvm::Ref<Model> body = this->type->getBodyModel(this->slotAnimations, this->movementSeqNextFrame, this->movementSeqFrame, this->seqNextFrame, this->seqDelayClock, this->seqFrame, movementSeq, this->movementSeqDelayClock, seq);
    if (body == nullptr) {
        return;
    }
    this->minY = body->getMinY();
    jvm::Ref<NpcType> resolvedType = this->type;
    if (resolvedType->multiNpcs != nullptr) {
        resolvedType = resolvedType->getMultiNpc();
    }
    jvm::Ref<Model> model;
    if (Preferences::characterShadowsOn && resolvedType->hasshadow) {
        model = ShadowModelList::getOrCreateShadow((jint)this->type->shadowcolormodifier1, this->seqStretches, movementSeq == nullptr ? seq : movementSeq, this->xFine, (jint)this->type->shadowcolor2, this->yFine, (jint)this->type->shadowcolor1, this->type->size, body, orientation, movementSeq == nullptr ? this->seqFrame : this->movementSeqFrame, this->tileHeight, (jint)this->type->shadowcolormodifier2);
        if (GlRenderer::enabled) {
            jfloat projDist = GlRenderer::getProjectionDistance();
            jfloat depthBias = GlRenderer::getDepthBias();
            GlRenderer::disableDepthMask();
            GlRenderer::setDepthBias(projDist, depthBias - 150.0f);
            model->render(0, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, INT64_C(-1), bitset, this->particleSystem);
            GlRenderer::enableDepthMask();
            GlRenderer::setDepthBias(projDist, depthBias);
        } else {
            model->render(0, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, INT64_C(-1), bitset, this->particleSystem);
        }
    }
    this->applyBodyLean(body);
    this->alignToTerrain(body, orientation);
    model = nullptr;
    if (this->spotAnimId != -1 && this->spotAnimFrame != -1) {
        jvm::Ref<SpotAnimType> spotAnimType = SpotAnimTypeList::get(this->spotAnimId);
        model = spotAnimType->constructModel(this->spotAnimNextFrame, this->spotAnimFrame, this->spotAnimDelayClock);
        if (model != nullptr) {
            model->translate(0, -this->spotAnimY, 0);
            if (spotAnimType->alignToTerrain) {
                if (PathingEntity::terrainPitchAngle != 0) {
                    model->rotateX(PathingEntity::terrainPitchAngle);
                }
                if (PathingEntity::terrainRollAngle != 0) {
                    model->rotateZ(PathingEntity::terrainRollAngle);
                }
                if (PathingEntity::terrainYOffset != 0) {
                    model->translate(0, PathingEntity::terrainYOffset, 0);
                }
            }
        }
    }
    if (!GlRenderer::enabled) {
        if (model != nullptr) {
            body = (jvm::jcast<SoftwareModel>(body))->mergeWith(model);
        }
        if (this->type->size == 1) {
            body->pickable = true;
        }
        body->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, this->particleSystem);
        return;
    }
    if (this->type->size == 1) {
        body->pickable = true;
    }
    body->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, this->particleSystem);
    if (model != nullptr) {
        if (this->type->size == 1) {
            model->pickable = true;
        }
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, this->particleSystem);
    }
}

// client!km.b (I)I
jint Npc::getBasId() {
    if (client::game != 0 && this->type->multiNpcs != nullptr) {
        jvm::Ref<NpcType> multiNpc = this->type->getMultiNpc();
        if (multiNpc != nullptr && multiNpc->bastypeid != -1) {
            return multiNpc->bastypeid;
        }
    }
    return this->basTypeId;
}

// client!km.a (IIIII)V
void Npc::updateModel(jint x, jint z, jint y, jint yaw, jint pitch) {
    if (this->type == nullptr) {
    }
}

// client!km.a (B)Z
jboolean Npc::isVisible() {
    return this->type != nullptr;
}

// client!km.a (ILclient!me;)V
void Npc::setNpcType(jvm::Ref<NpcType> npcType) {
    this->type = npcType;
    if (this->particleSystem != nullptr) {
        this->particleSystem->update();
    }
}


} // namespace rt4
