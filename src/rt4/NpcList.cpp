// rt4/NpcList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/NpcList.h"

#include <cmath>

#include "rt4/BasType.h"
#include "rt4/Camera.h"
#include "rt4/Npc.h"
#include "rt4/NpcType.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SlotAnimation.h"
#include "rt4/SoundPlayer.h"
#include "rt4/SpotAnimType.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- NpcList ---------------------------------------------------------------

jvm::JArray<jvm::Ref<Npc> > NpcList::npcs;
jvm::JArray<jint> NpcList::ids;
jint NpcList::size = 0;

NpcList::NpcList() {
}

NpcList::~NpcList() {
}

// client!ig.a (I)V
void NpcList::processAllNpcs() {
    for (jint i = 0; i < NpcList::size; i++) {
        jint npcId = NpcList::ids[i];
        jvm::Ref<Npc> npc = NpcList::npcs[npcId];
        if (npc != nullptr) {
            NpcList::processEntity(npc->type->size, npc);
        }
    }
}

// client!vg.a (IILclient!fe;)V
void NpcList::processEntity(jint entitySize, jvm::Ref<PathingEntity> entity) {
    if (client::loop < entity->forceMoveCyclesToStart) {
        NpcList::lerpToForceMoveStart(entity);
    } else if (entity->forceMoveCyclesToDest >= client::loop) {
        NpcList::lerpToForceMoveDest(entity);
    } else {
        NpcList::processMovement(entity);
    }
    if ((entity->xFine < 128) || (entity->yFine < 128) || (entity->xFine >= 13184) || (entity->yFine >= 13184)) {
        entity->seqId = -1;
        entity->spotAnimId = -1;
        entity->forceMoveCyclesToStart = 0;
        entity->forceMoveCyclesToDest = 0;
        entity->xFine = entity->movementQueueX[0] * 128 + entity->getSize() * 64;
        entity->yFine = entity->movementQueueY[0] * 128 + entity->getSize() * 64;
        entity->resetMovementQueue();
    }
    if (static_cast<const jvm::JObject*>(entity.get()) == static_cast<const jvm::JObject*>(PlayerList::self.get()) && ((entity->xFine < 1536) || (entity->yFine < 1536) || (entity->xFine >= 11776) || (entity->yFine >= 11776))) {
        entity->spotAnimId = -1;
        entity->forceMoveCyclesToStart = 0;
        entity->forceMoveCyclesToDest = 0;
        entity->seqId = -1;
        entity->xFine = entity->movementQueueX[0] * 128 + entity->getSize() * 64;
        entity->yFine = entity->movementQueueY[0] * 128 + entity->getSize() * 64;
        entity->resetMovementQueue();
    }
    NpcList::processFacing(entity);
    NpcList::processAnimations(entity);
}

// client!bh.a (Lclient!fe;Z)V
void NpcList::lerpToForceMoveStart(jvm::Ref<PathingEntity> entity) {
    jint toStartCyclesLeft = entity->forceMoveCyclesToStart - client::loop;
    jint startXFine = entity->forceMoveStartX * 128 + entity->getSize() * 64;
    jint startYFine = entity->forceMoveStartY * 128 + entity->getSize() * 64;
    if (entity->forceMoveDirection == 0) {
        entity->targetAngle = 1024;
    }
    entity->xFine += jvm::idiv((startXFine - entity->xFine), toStartCyclesLeft);
    entity->yFine += jvm::idiv((startYFine - entity->yFine), toStartCyclesLeft);
    if (entity->forceMoveDirection == 1) {
        entity->targetAngle = 1536;
    }
    entity->movementCatchupTicks = 0;
    if (entity->forceMoveDirection == 2) {
        entity->targetAngle = 0;
    }
    if (entity->forceMoveDirection == 3) {
        entity->targetAngle = 512;
    }
}

// client!wl.a (Lclient!fe;B)V
void NpcList::lerpToForceMoveDest(jvm::Ref<PathingEntity> entity) {
    if ((client::loop == entity->forceMoveCyclesToDest) || (entity->seqId == -1) || (entity->seqDelay != 0) || (entity->seqDelayClock + 1 > SeqTypeList::get(entity->seqId)->frameDelay[entity->seqFrame])) {
        jint cyclesDiff = entity->forceMoveCyclesToDest - entity->forceMoveCyclesToStart;
        jint lerpCyclesRemaining = client::loop - entity->forceMoveCyclesToStart;
        jint startXFine = entity->forceMoveStartX * 128 + entity->getSize() * 64;
        jint startYFine = entity->forceMoveStartY * 128 + entity->getSize() * 64;
        jint destXFine = entity->forceMoveDestX * 128 + entity->getSize() * 64;
        jint destYFine = entity->forceMoveDestY * 128 + entity->getSize() * 64;
        entity->xFine = jvm::idiv((lerpCyclesRemaining * destXFine + startXFine * (cyclesDiff - lerpCyclesRemaining)), cyclesDiff);
        entity->yFine = jvm::idiv((destYFine * lerpCyclesRemaining + startYFine * (cyclesDiff - lerpCyclesRemaining)), cyclesDiff);
    }
    entity->movementCatchupTicks = 0;
    if (entity->forceMoveDirection == 0) {
        entity->targetAngle = 1024;
    }
    if (entity->forceMoveDirection == 1) {
        entity->targetAngle = 1536;
    }
    if (entity->forceMoveDirection == 2) {
        entity->targetAngle = 0;
    }
    if (entity->forceMoveDirection == 3) {
        entity->targetAngle = 512;
    }
    entity->currentAngle = entity->targetAngle;
}

// client!ia.a (BLclient!fe;)V
void NpcList::processMovement(jvm::Ref<PathingEntity> entity) {
    jvm::Ref<BasType> bas = entity->getBasType();
    entity->movementSeqId = bas->idleAnimationId;
    if (entity->movementQueueSize == 0) {
        entity->movementCatchupTicks = 0;
        return;
    }
    if (entity->seqId != -1 && entity->seqDelay == 0) {
        jvm::Ref<SeqType> seq = SeqTypeList::get(entity->seqId);
        if (entity->seqMovementSteps > 0 && seq->looptype == 0) {
            entity->movementCatchupTicks++;
            return;
        }
        if (entity->seqMovementSteps <= 0 && seq->movetype == 0) {
            entity->movementCatchupTicks++;
            return;
        }
    }
    jint startX = entity->xFine;
    jint startY = entity->yFine;
    jint destX = entity->movementQueueX[entity->movementQueueSize - 1] * 128 + entity->getSize() * 64;
    jint destY = entity->movementQueueY[entity->movementQueueSize - 1] * 128 + entity->getSize() * 64;
    if ((destX - startX > 256) || (destX - startX < -256) || (destY - startY > 256) || (destY - startY < -256)) {
        entity->xFine = destX;
        entity->yFine = destY;
        return;
    }
    if (destX <= startX) {
        if (startX <= destX) {
            if (destY > startY) {
                entity->targetAngle = 1024;
            } else if (startY > destY) {
                entity->targetAngle = 0;
            }
        } else if (destY > startY) {
            entity->targetAngle = 768;
        } else if (destY < startY) {
            entity->targetAngle = 256;
        } else {
            entity->targetAngle = 512;
        }
    } else if (destY > startY) {
        entity->targetAngle = 1280;
    } else if (startY > destY) {
        entity->targetAngle = 1792;
    } else {
        entity->targetAngle = 1536;
    }
    jint angleDiff = (entity->targetAngle - entity->currentAngle) & 0x7FF;
    jint walkAnimId = bas->walkFullTurnAnimationId;
    if (angleDiff > 1024) {
        angleDiff -= 2048;
    }
    jboolean rotateOnMove = true;
    jbyte speedMultiplier = (jbyte)1;
    if (angleDiff >= -256 && angleDiff <= 256) {
        walkAnimId = bas->walkAnimation;
    } else if (angleDiff >= 256 && angleDiff < 768) {
        walkAnimId = bas->walkCWTurnAnimationId;
    } else if (angleDiff >= -768 && angleDiff <= -256) {
        walkAnimId = bas->walkCCWTurnAnimationId;
    }
    jint speed = 4;
    if (walkAnimId == -1) {
        walkAnimId = bas->walkAnimation;
    }
    entity->movementSeqId = walkAnimId;
    if (jvm::instanceOf<Npc>(entity)) {
        rotateOnMove = (jvm::jcast<Npc>(entity))->type->rotationflag;
    }
    if (rotateOnMove) {
        if (entity->currentAngle != entity->targetAngle && entity->faceEntity == -1 && entity->turnSpeed != 0) {
            speed = 2;
        }
        if (entity->movementQueueSize > 2) {
            speed = 6;
        }
        if (entity->movementQueueSize > 3) {
            speed = 8;
        }
        if (entity->movementCatchupTicks > 0 && entity->movementQueueSize > 1) {
            speed = 8;
            entity->movementCatchupTicks--;
        }
    } else {
        if (entity->movementQueueSize > 1) {
            speed = 6;
        }
        if (entity->movementQueueSize > 2) {
            speed = 8;
        }
        if (entity->movementCatchupTicks > 0 && entity->movementQueueSize > 1) {
            entity->movementCatchupTicks--;
            speed = 8;
        }
    }
    if (entity->movementQueueSpeed[entity->movementQueueSize - 1] == 2) {
        speed <<= 1;
        speedMultiplier = (jbyte)2;
    } else if (entity->movementQueueSpeed[entity->movementQueueSize - 1] == 0) {
        speedMultiplier = (jbyte)0;
        speed >>= 1;
    }
    if ((speed < 8) || (bas->runAnimationId == -1)) {
        if (bas->slowWalkAnimationId != -1 && speedMultiplier == 0) {
            if (bas->walkFullTurnAnimationId == entity->movementSeqId && bas->slowWalkFullTurnAnimationId != -1) {
                entity->movementSeqId = bas->slowWalkFullTurnAnimationId;
            } else if (bas->walkCCWTurnAnimationId == entity->movementSeqId && bas->slowWalkCCWTurnAnimationId != -1) {
                entity->movementSeqId = bas->slowWalkCCWTurnAnimationId;
            } else if (bas->walkCWTurnAnimationId == entity->movementSeqId && bas->slowWalkCWTurnAnimationId != -1) {
                entity->movementSeqId = bas->slowWalkCWTurnAnimationId;
            } else {
                entity->movementSeqId = bas->slowWalkAnimationId;
            }
        }
    } else if (bas->walkFullTurnAnimationId == entity->movementSeqId && bas->runFullTurnAnimationId != -1) {
        entity->movementSeqId = bas->runFullTurnAnimationId;
    } else if (entity->movementSeqId == bas->walkCCWTurnAnimationId && bas->runCCWTurnAnimationId != -1) {
        entity->movementSeqId = bas->runCCWTurnAnimationId;
    } else if (entity->movementSeqId == bas->walkCWTurnAnimationId && bas->runCWTurnAnimationId != -1) {
        entity->movementSeqId = bas->runCWTurnAnimationId;
    } else {
        entity->movementSeqId = bas->runAnimationId;
    }
    if (bas->movementAcceleration != -1) {
        speed <<= 7;
        if (entity->movementQueueSize == 1) {
            jint distX = (destX >= entity->xFine ? destX - entity->xFine : -destX + entity->xFine) << 7;
            jint speedSq = entity->movementSpeed * entity->movementSpeed;
            jint distY = (destY < entity->yFine ? entity->yFine - destY : -entity->yFine + destY) << 7;
            jint maxDist = distX > distY ? distX : distY;
            jint decelDist = bas->movementAcceleration * 2 * maxDist;
            if (decelDist < speedSq) {
                entity->movementSpeed /= 2;
            } else if (maxDist < speedSq / 2) {
                entity->movementSpeed -= bas->movementAcceleration;
                if (entity->movementSpeed < 0) {
                    entity->movementSpeed = 0;
                }
            } else if (entity->movementSpeed < speed) {
                entity->movementSpeed += bas->movementAcceleration;
                if (entity->movementSpeed > speed) {
                    entity->movementSpeed = speed;
                }
            }
        } else if (speed > entity->movementSpeed) {
            entity->movementSpeed += bas->movementAcceleration;
            if (speed < entity->movementSpeed) {
                entity->movementSpeed = speed;
            }
        } else if (entity->movementSpeed > 0) {
            entity->movementSpeed -= bas->movementAcceleration;
            if (entity->movementSpeed < 0) {
                entity->movementSpeed = 0;
            }
        }
        speed = entity->movementSpeed >> 7;
        if (speed < 1) {
            speed = 1;
        }
    }
    if (startX < destX) {
        entity->xFine += speed;
        if (destX < entity->xFine) {
            entity->xFine = destX;
        }
    } else if (startX > destX) {
        entity->xFine -= speed;
        if (destX > entity->xFine) {
            entity->xFine = destX;
        }
    }
    if (startY < destY) {
        entity->yFine += speed;
        if (entity->yFine > destY) {
            entity->yFine = destY;
        }
    } else if (destY < startY) {
        entity->yFine -= speed;
        if (destY > entity->yFine) {
            entity->yFine = destY;
        }
    }
    if (entity->xFine == destX && destY == entity->yFine) {
        entity->movementQueueSize--;
        if (entity->seqMovementSteps > 0) {
            entity->seqMovementSteps--;
        }
    }
}

// client!cm.a (ILclient!fe;)V
void NpcList::processFacing(jvm::Ref<PathingEntity> entity) {
    if (entity->turnSpeed == 0) {
        return;
    }
    jvm::Ref<BasType> bas = entity->getBasType();
    jint dx = 0;
    jint dy = 0;
    if (entity->faceEntity != -1 && entity->faceEntity < 32768) {
        jvm::Ref<Npc> npc = NpcList::npcs[entity->faceEntity];
        if (npc != nullptr) {
            dy = entity->yFine - npc->yFine;
            dx = entity->xFine - npc->xFine;
            if ((dx != 0) || (dy != 0)) {
                entity->targetAngle = jvm::d2i((std::atan2((jdouble)dx, (jdouble)dy) * 325.949)) & 0x7FF;
            }
        }
    }
    jint dy2 = 0;
    jint idx = 0;
    if (entity->faceEntity >= 32768) {
        idx = entity->faceEntity - 32768;
        if (idx == PlayerList::selfId) {
            idx = 2047;
        }
        jvm::Ref<Player> player = PlayerList::players[idx];
        if (player != nullptr) {
            dy2 = entity->yFine - player->yFine;
            dy = entity->xFine - player->xFine;
            if ((dy != 0) || (dy2 != 0)) {
                entity->targetAngle = jvm::d2i((std::atan2((jdouble)dy, (jdouble)dy2) * 325.949)) & 0x7FF;
            }
        }
    }
    if (((entity->faceX != 0) || (entity->faceY != 0)) && ((entity->movementQueueSize == 0) || (entity->movementCatchupTicks > 0))) {
        idx = entity->xFine - (entity->faceX - Camera::originX - Camera::originX) * 64;
        dx = entity->yFine - (entity->faceY - Camera::originY - Camera::originY) * 64;
        if ((idx != 0) || (dx != 0)) {
            entity->targetAngle = jvm::d2i((std::atan2((jdouble)idx, (jdouble)dx) * 325.949)) & 0x7FF;
        }
        entity->faceY = 0;
        entity->faceX = 0;
    }
    idx = (entity->targetAngle - entity->currentAngle) & 0x7FF;
    if (idx == 0) {
        entity->standingTurnCounter = 0;
        entity->yawVelocity = 0;
    } else if (bas->yawAcceleration == 0) {
        entity->standingTurnCounter++;
        jboolean turning = false;
        if (idx > 1024) {
            entity->currentAngle -= entity->turnSpeed;
            turning = true;
            if ((idx < entity->turnSpeed) || (idx > 2048 - entity->turnSpeed)) {
                entity->currentAngle = entity->targetAngle;
                turning = false;
            }
            if (bas->idleAnimationId == entity->movementSeqId && ((entity->standingTurnCounter > 25) || turning)) {
                if (bas->standingCCWTurn == -1) {
                    entity->movementSeqId = bas->walkAnimation;
                } else {
                    entity->movementSeqId = bas->standingCCWTurn;
                }
            }
        } else {
            turning = true;
            entity->currentAngle += entity->turnSpeed;
            if ((entity->turnSpeed > idx) || (idx > 2048 - entity->turnSpeed)) {
                turning = false;
                entity->currentAngle = entity->targetAngle;
            }
            if (bas->idleAnimationId == entity->movementSeqId && ((entity->standingTurnCounter > 25) || turning)) {
                if (bas->standingCWTurn == -1) {
                    entity->movementSeqId = bas->walkAnimation;
                } else {
                    entity->movementSeqId = bas->standingCWTurn;
                }
            }
        }
        entity->currentAngle &= 0x7FF;
    } else {
        if (bas->idleAnimationId == entity->movementSeqId && entity->standingTurnCounter > 25) {
            if (bas->standingCWTurn == -1) {
                entity->movementSeqId = bas->walkAnimation;
            } else {
                entity->movementSeqId = bas->standingCWTurn;
            }
        }
        dx = entity->targetAngle << 5;
        if (dx != entity->preciseTargetYaw) {
            entity->yawDistanceTraveled = 0;
            entity->preciseTargetYaw = dx;
            dy = (dx - entity->preciseYaw) & 0xFFFF;
            dy2 = jvm::idiv(entity->yawVelocity * entity->yawVelocity, (bas->yawAcceleration * 2));
            jint maxDecel = 0;
            if (entity->yawVelocity > 0 && dy >= dy2 && dy - dy2 < 32768) {
                entity->yawDecelThreshold = dy / 2;
                entity->yawAccelerating = true;
                maxDecel = jvm::idiv(bas->yawMaxSpeed * bas->yawMaxSpeed, (bas->yawAcceleration * 2));
                if (maxDecel > 32767) {
                    maxDecel = 32767;
                }
                if (maxDecel < entity->yawDecelThreshold) {
                    entity->yawDecelThreshold = dy - maxDecel;
                }
            } else if (entity->yawVelocity < 0 && dy2 <= 65536 - dy && 65536 - dy - dy2 < 32768) {
                entity->yawDecelThreshold = (65536 - dy) / 2;
                entity->yawAccelerating = true;
                maxDecel = jvm::idiv(bas->yawMaxSpeed * bas->yawMaxSpeed, (bas->yawAcceleration * 2));
                if (maxDecel > 32767) {
                    maxDecel = 32767;
                }
                if (maxDecel < entity->yawDecelThreshold) {
                    entity->yawDecelThreshold = 65536 - dy - maxDecel;
                }
            } else {
                entity->yawAccelerating = false;
            }
        }
        if (entity->yawVelocity == 0) {
            dy = (entity->preciseTargetYaw - entity->preciseYaw) & 0xFFFF;
            if (dy < bas->yawAcceleration) {
                entity->preciseYaw = entity->preciseTargetYaw;
            } else {
                entity->yawDistanceTraveled = 0;
                dy2 = jvm::idiv(bas->yawMaxSpeed * bas->yawMaxSpeed, (bas->yawAcceleration * 2));
                entity->yawAccelerating = true;
                if (dy2 > 32767) {
                    dy2 = 32767;
                }
                if (dy >= 32768) {
                    entity->yawVelocity = -bas->yawAcceleration;
                    entity->yawDecelThreshold = (65536 - dy) / 2;
                    if (dy2 < entity->yawDecelThreshold) {
                        entity->yawDecelThreshold = 65536 - dy - dy2;
                    }
                } else {
                    entity->yawVelocity = bas->yawAcceleration;
                    entity->yawDecelThreshold = dy / 2;
                    if (dy2 < entity->yawDecelThreshold) {
                        entity->yawDecelThreshold = dy - dy2;
                    }
                }
            }
        } else if (entity->yawVelocity <= 0) {
            if (entity->yawDistanceTraveled >= entity->yawDecelThreshold) {
                entity->yawAccelerating = false;
            }
            if (!entity->yawAccelerating) {
                entity->yawVelocity += bas->yawAcceleration;
                if (entity->yawVelocity > 0) {
                    entity->yawVelocity = 0;
                }
            } else if (-bas->yawMaxSpeed < entity->yawVelocity) {
                entity->yawVelocity -= bas->yawAcceleration;
            }
        } else {
            if (entity->yawDecelThreshold <= entity->yawDistanceTraveled) {
                entity->yawAccelerating = false;
            }
            if (!entity->yawAccelerating) {
                entity->yawVelocity -= bas->yawAcceleration;
                if (entity->yawVelocity < 0) {
                    entity->yawVelocity = 0;
                }
            } else if (entity->yawVelocity < bas->yawMaxSpeed) {
                entity->yawVelocity += bas->yawAcceleration;
            }
        }
        entity->preciseYaw += entity->yawVelocity;
        entity->preciseYaw &= 0xFFFF;
        if (entity->yawVelocity <= 0) {
            entity->yawDistanceTraveled -= entity->yawVelocity;
        } else {
            entity->yawDistanceTraveled += entity->yawVelocity;
        }
        entity->currentAngle = entity->preciseYaw >> 5;
    }
}

// client!ck.a (Lclient!fe;I)V
void NpcList::processAnimations(jvm::Ref<PathingEntity> entity) {
    entity->seqStretches = false;
    jvm::Ref<SeqType> seq;
    if (entity->movementSeqId != -1) {
        seq = SeqTypeList::get(entity->movementSeqId);
        if ((seq == nullptr) || (seq->frames == nullptr)) {
            entity->movementSeqId = -1;
        } else {
            entity->movementSeqDelayClock++;
            if (seq->frames.length() > entity->movementSeqFrame && entity->movementSeqDelayClock > seq->frameDelay[entity->movementSeqFrame]) {
                entity->movementSeqDelayClock = 1;
                entity->movementSeqFrame++;
                entity->movementSeqNextFrame++;
                SoundPlayer::playSeqSound(entity->yFine, seq, entity->xFine, static_cast<const jvm::JObject*>(entity.get()) == static_cast<const jvm::JObject*>(PlayerList::self.get()), entity->movementSeqFrame);
            }
            if (entity->movementSeqFrame >= seq->frames.length()) {
                entity->movementSeqFrame = 0;
                entity->movementSeqDelayClock = 0;
                SoundPlayer::playSeqSound(entity->yFine, seq, entity->xFine, static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(entity.get()), entity->movementSeqFrame);
            }
            entity->movementSeqNextFrame = entity->movementSeqFrame + 1;
            if (entity->movementSeqNextFrame >= seq->frames.length()) {
                entity->movementSeqNextFrame = 0;
            }
        }
    }
    jint i = 0;
    if (entity->spotAnimId != -1 && client::loop >= entity->spotAnimStart) {
        i = SpotAnimTypeList::get(entity->spotAnimId)->seqId;
        if (i == -1) {
            entity->spotAnimId = -1;
        } else {
            jvm::Ref<SeqType> spotSeq = SeqTypeList::get(i);
            if ((spotSeq == nullptr) || (spotSeq->frames == nullptr)) {
                entity->spotAnimId = -1;
            } else {
                if (entity->spotAnimFrame < 0) {
                    entity->spotAnimFrame = 0;
                    SoundPlayer::playSeqSound(entity->yFine, spotSeq, entity->xFine, static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(entity.get()), 0);
                }
                entity->spotAnimDelayClock++;
                if (entity->spotAnimFrame < spotSeq->frames.length() && spotSeq->frameDelay[entity->spotAnimFrame] < entity->spotAnimDelayClock) {
                    entity->spotAnimFrame++;
                    entity->spotAnimDelayClock = 1;
                    SoundPlayer::playSeqSound(entity->yFine, spotSeq, entity->xFine, static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(entity.get()), entity->spotAnimFrame);
                }
                if (entity->spotAnimFrame >= spotSeq->frames.length()) {
                    entity->spotAnimId = -1;
                }
                entity->spotAnimNextFrame = entity->spotAnimFrame + 1;
                if (spotSeq->frames.length() <= entity->spotAnimNextFrame) {
                    entity->spotAnimNextFrame = -1;
                }
            }
        }
    }
    if (entity->seqId != -1 && entity->seqDelay <= 1) {
        seq = SeqTypeList::get(entity->seqId);
        if (seq->looptype == 1 && entity->seqMovementSteps > 0 && client::loop >= entity->forceMoveCyclesToStart && client::loop > entity->forceMoveCyclesToDest) {
            entity->seqDelay = 1;
            return;
        }
    }
    if (entity->seqId != -1 && entity->seqDelay == 0) {
        seq = SeqTypeList::get(entity->seqId);
        if ((seq == nullptr) || (seq->frames == nullptr)) {
            entity->seqId = -1;
        } else {
            entity->seqDelayClock++;
            if (entity->seqFrame < seq->frames.length() && entity->seqDelayClock > seq->frameDelay[entity->seqFrame]) {
                entity->seqDelayClock = 1;
                entity->seqFrame++;
                SoundPlayer::playSeqSound(entity->yFine, seq, entity->xFine, static_cast<const jvm::JObject*>(entity.get()) == static_cast<const jvm::JObject*>(PlayerList::self.get()), entity->seqFrame);
            }
            if (seq->frames.length() <= entity->seqFrame) {
                entity->seqFrame -= seq->replayoff;
                entity->seqReplayCount++;
                if (entity->seqReplayCount >= seq->replaycount) {
                    entity->seqId = -1;
                } else if (entity->seqFrame >= 0 && seq->frames.length() > entity->seqFrame) {
                    SoundPlayer::playSeqSound(entity->yFine, seq, entity->xFine, static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(entity.get()), entity->seqFrame);
                } else {
                    entity->seqId = -1;
                }
            }
            entity->seqNextFrame = entity->seqFrame + 1;
            if (entity->seqNextFrame >= seq->frames.length()) {
                entity->seqNextFrame -= seq->replayoff;
                if (seq->replaycount <= entity->seqReplayCount + 1) {
                    entity->seqNextFrame = -1;
                } else if ((entity->seqNextFrame < 0) || (entity->seqNextFrame >= seq->frames.length())) {
                    entity->seqNextFrame = -1;
                }
            }
            entity->seqStretches = seq->stretches;
        }
    }
    if (entity->seqDelay > 0) {
        entity->seqDelay--;
    }
    for (i = 0; i < entity->slotAnimations.length(); i++) {
        jvm::Ref<SlotAnimation> slotAnim = entity->slotAnimations[i];
        if (slotAnim != nullptr) {
            if (slotAnim->startDelay > 0) {
                slotAnim->startDelay--;
            } else {
                jvm::Ref<SeqType> slotSeq = SeqTypeList::get(slotAnim->seqId);
                if ((slotSeq == nullptr) || (slotSeq->frames == nullptr)) {
                    entity->slotAnimations[i] = nullptr;
                } else {
                    slotAnim->delayClock++;
                    if (slotAnim->currentFrame < slotSeq->frames.length() && slotAnim->delayClock > slotSeq->frameDelay[slotAnim->currentFrame]) {
                        slotAnim->currentFrame++;
                        slotAnim->delayClock = 1;
                        SoundPlayer::playSeqSound(entity->yFine, slotSeq, entity->xFine, static_cast<const jvm::JObject*>(entity.get()) == static_cast<const jvm::JObject*>(PlayerList::self.get()), slotAnim->currentFrame);
                    }
                    if (slotSeq->frames.length() <= slotAnim->currentFrame) {
                        slotAnim->replayCount++;
                        slotAnim->currentFrame -= slotSeq->replayoff;
                        if (slotSeq->replaycount <= slotAnim->replayCount) {
                            entity->slotAnimations[i] = nullptr;
                        } else if (slotAnim->currentFrame >= 0 && slotAnim->currentFrame < slotSeq->frames.length()) {
                            SoundPlayer::playSeqSound(entity->yFine, slotSeq, entity->xFine, static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(entity.get()), slotAnim->currentFrame);
                        } else {
                            entity->slotAnimations[i] = nullptr;
                        }
                    }
                    slotAnim->nextFrame = slotAnim->currentFrame + 1;
                    if (slotSeq->frames.length() <= slotAnim->nextFrame) {
                        slotAnim->nextFrame -= slotSeq->replayoff;
                        if (slotAnim->replayCount + 1 >= slotSeq->replaycount) {
                            slotAnim->nextFrame = -1;
                        } else if ((slotAnim->nextFrame < 0) || (slotSeq->frames.length() <= slotAnim->nextFrame)) {
                            slotAnim->nextFrame = -1;
                        }
                    }
                }
            }
        }
    }
}

// static initializers, in Java's textual order
void NpcList::clinit() {
    npcs = jvm::JArray<jvm::Ref<Npc> >(32768);
    ids = jvm::JArray<jint>(32768);
}


} // namespace rt4
