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

Npc::Npc() {
}

Npc::~Npc() {
    Npc::finalize();   // Java ran finalize() when the object became unreachable
}

int Npc::getSound(jvm::Ref<Npc> npc) {
    jvm::Ref<NpcType> npcType = npc->type;
    if (npcType->multiNpcs != nullptr) {
        npcType = npcType->getMultiNpc();
        if (npcType == nullptr) {
            return -1;
        }
    }
    int sound = npcType->walkSound;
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

void Npc::finalize() {
}

int Npc::getMinY() {
    return minY;
}

void Npc::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) {
    if (type == nullptr) {
        return;
    }
    jvm::Ref<SeqType> seq = seqId != -1 && seqDelay == 0 ? SeqTypeList::get(seqId) : jvm::Ref<SeqType>();
    jvm::Ref<SeqType> movementSeq = (movementSeqId == -1) || (movementSeqId == getBasType()->idleAnimationId && seq != nullptr) ? jvm::Ref<SeqType>() : SeqTypeList::get(movementSeqId);
    jvm::Ref<Model> body = type->getBodyModel(slotAnimations, movementSeqNextFrame, movementSeqFrame, seqNextFrame, seqDelayClock, seqFrame, movementSeq, movementSeqDelayClock, seq);
    if (body == nullptr) {
        return;
    }
    minY = body->getMinY();
    jvm::Ref<NpcType> resolvedType = type;
    if (resolvedType->multiNpcs != nullptr) {
        resolvedType = resolvedType->getMultiNpc();
    }
    jvm::Ref<Model> model;
    if (Preferences::characterShadowsOn && resolvedType->hasshadow) {
        model = ShadowModelList::getOrCreateShadow((int)type->shadowcolormodifier1, seqStretches, movementSeq == nullptr ? seq : movementSeq, xFine, (int)type->shadowcolor2, yFine, (int)type->shadowcolor1, type->size, body, orientation, movementSeq == nullptr ? seqFrame : movementSeqFrame, tileHeight, (int)type->shadowcolormodifier2);
        if (GlRenderer::enabled) {
            float projDist = GlRenderer::getProjectionDistance();
            float depthBias = GlRenderer::getDepthBias();
            GlRenderer::disableDepthMask();
            GlRenderer::setDepthBias(projDist, depthBias - 150.0f);
            model->render(0, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, INT64_C(-1), bitset, particleSystem);
            GlRenderer::enableDepthMask();
            GlRenderer::setDepthBias(projDist, depthBias);
        } else {
            model->render(0, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, INT64_C(-1), bitset, particleSystem);
        }
    }
    applyBodyLean(body);
    alignToTerrain(body, orientation);
    model = nullptr;
    if (spotAnimId != -1 && spotAnimFrame != -1) {
        jvm::Ref<SpotAnimType> spotAnimType = SpotAnimTypeList::get(spotAnimId);
        model = spotAnimType->constructModel(spotAnimNextFrame, spotAnimFrame, spotAnimDelayClock);
        if (model != nullptr) {
            model->translate(0, -spotAnimY, 0);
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
        if (type->size == 1) {
            body->pickable = true;
        }
        body->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particleSystem);
        return;
    }
    if (type->size == 1) {
        body->pickable = true;
    }
    body->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particleSystem);
    if (model != nullptr) {
        if (type->size == 1) {
            model->pickable = true;
        }
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particleSystem);
    }
}

int Npc::getBasId() {
    if (client::game != 0 && type->multiNpcs != nullptr) {
        jvm::Ref<NpcType> multiNpc = type->getMultiNpc();
        if (multiNpc != nullptr && multiNpc->bastypeid != -1) {
            return multiNpc->bastypeid;
        }
    }
    return basTypeId;
}

void Npc::updateModel(int x, int z, int y, int yaw, int pitch) {
    if (type == nullptr) {
    }
}

bool Npc::isVisible() {
    return type != nullptr;
}

void Npc::setNpcType(jvm::Ref<NpcType> npcType) {
    type = npcType;
    if (particleSystem != nullptr) {
        particleSystem->update();
    }
}

} // namespace rt4
