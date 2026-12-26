#include "world/Npc.h"

#include "client/client.h"
#include "config/BasType.h"
#include "config/NpcType.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SlotAnimation.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/SoftwareModel.h"
#include "world/CharacterShadow.h"
#include "world/ParticleSystem.h"
#include "world/PathingEntity.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Npc::Npc() = default;

Npc::~Npc() {
    Npc::finalize();   // Java ran finalize() when the object became unreachable
}

int Npc::getSound(Ref<Npc> npc) {
    Ref<NpcType> npcType = npc->type;
    if (npcType->multiNpcs != nullptr) {
        npcType = npcType->getMultiNpc();
        if (npcType == nullptr) {
            return -1;
        }
    }
    int sound = npcType->walkSound;
    Ref<BasType> npcBas = npc->getBasType();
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

void Npc::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, Ref<ParticleSystem> particles) {
    if (type == nullptr) {
        return;
    }
    Ref<SeqType> seq = seqId != -1 && seqDelay == 0 ? SeqTypeList::get(seqId) : Ref<SeqType>();
    Ref<SeqType> movementSeq = (movementSeqId == -1) || (movementSeqId == getBasType()->idleAnimationId && seq != nullptr) ? Ref<SeqType>() : SeqTypeList::get(movementSeqId);
    Ref<Model> body = type->getBodyModel(slotAnimations, movementSeqNextFrame, movementSeqFrame, seqNextFrame, seqDelayClock, seqFrame, movementSeq, movementSeqDelayClock, seq);
    if (body == nullptr) {
        return;
    }
    minY = body->getMinY();
    Ref<NpcType> resolvedType = type;
    if (resolvedType->multiNpcs != nullptr) {
        resolvedType = resolvedType->getMultiNpc();
    }
    Ref<Model> model;
    if (Preferences::characterShadowsOn && resolvedType->hasshadow) {
        const CharacterShadow::Look look = {type->shadowcolor1, type->shadowcolor2, type->shadowcolormodifier1, type->shadowcolormodifier2, type->size};
        const bool isMoving = movementSeq != nullptr;
        model = CharacterShadow::make(look, {body.get(), isMoving ? movementSeq.get() : seq.get(), isMoving ? movementSeqFrame : seqFrame, orientation, seqStretches, xFine, yFine, tileHeight});
        if (GlRenderer::enabled) {
            float projDist = GlRenderer::getDepthBiasDistance();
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
        Ref<SpotAnimType> spotAnimType = SpotAnimTypeList::get(spotAnimId);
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
            body = (castRef<SoftwareModel>(body))->joinedWith(model);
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
        Ref<NpcType> multiNpc = type->getMultiNpc();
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

void Npc::setNpcType(Ref<NpcType> npcType) {
    type = npcType;
    if (particleSystem != nullptr) {
        particleSystem->update();
    }
}

} // namespace rt4
