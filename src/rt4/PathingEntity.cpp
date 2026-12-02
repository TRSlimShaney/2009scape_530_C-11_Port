// rt4/PathingEntity.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PathingEntity.h"

#include <cmath>

#include "rt4/BasType.h"
#include "rt4/BasTypeList.h"
#include "rt4/Entity.h"
#include "rt4/FogManager.h"
#include "rt4/GlRenderer.h"
#include "rt4/JagString.h"
#include "rt4/MathUtils.h"
#include "rt4/Model.h"
#include "rt4/ParticleSystem.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/SceneGraph.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SlotAnimation.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PathingEntity ---------------------------------------------------------

jvm::JArray<jint> PathingEntity::ANGLES;
jint PathingEntity::terrainRollAngle = 0;
jint PathingEntity::terrainPitchAngle = 0;
jint PathingEntity::terrainYOffset = 0;

PathingEntity::PathingEntity() {
    this->movementQueueY = jvm::JArray<jint>(10);  // field initializer
    this->hitVisibleUntil = jvm::JArray<jint>(4);  // field initializer
    this->movementQueueX = jvm::JArray<jint>(10);  // field initializer
    this->movementQueueSpeed = jvm::JArray<jbyte>(10);  // field initializer
    this->slotAnimations = jvm::JArray<jvm::Ref<SlotAnimation> >(12);  // field initializer
    this->hitTypes = jvm::JArray<jint>(4);  // field initializer
    this->hitDamages = jvm::JArray<jint>(4);  // field initializer
}

PathingEntity::~PathingEntity() {
}

// client!fe.b (Z)Lclient!ck;
jvm::Ref<BasType> PathingEntity::getBasType() {
    jint basId = this->getBasId();
    return basId == -1 ? BasType::DEFAULT : BasTypeList::get(basId);
}

// client!fe.a (B)Z
jboolean PathingEntity::isVisible() {
    return false;
}

// client!fe.a (IIIIZ)V
void PathingEntity::teleport(jint sizeOffset, jint tileX, jint tileY, jboolean teleporting) {
    if (this->seqId != -1 && SeqTypeList::get(this->seqId)->movetype == 1) {
        this->seqId = -1;
    }
    if (!teleporting) {
        jint dx = tileX - this->movementQueueX[0];
        jint dy = tileY - this->movementQueueY[0];
        if (dx >= -8 && dx <= 8 && dy >= -8 && dy <= 8) {
            if (this->movementQueueSize < 9) {
                this->movementQueueSize++;
            }
            for (jint i = this->movementQueueSize; i > 0; i--) {
                this->movementQueueX[i] = this->movementQueueX[i - 1];
                this->movementQueueY[i] = this->movementQueueY[i - 1];
                this->movementQueueSpeed[i] = this->movementQueueSpeed[i - 1];
            }
            this->movementQueueSpeed[0] = (jbyte)1;
            this->movementQueueX[0] = tileX;
            this->movementQueueY[0] = tileY;
            return;
        }
    }
    this->movementCatchupTicks = 0;
    this->movementQueueX[0] = tileX;
    this->movementQueueY[0] = tileY;
    this->movementQueueSize = 0;
    this->seqMovementSteps = 0;
    this->yFine = sizeOffset * 64 + this->movementQueueY[0] * 128;
    this->xFine = sizeOffset * 64 + this->movementQueueX[0] * 128;
    if (GlRenderer::enabled && static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(this)) {
        FogManager::setInstantFade();
    }
}

// client!fe.a (IBI)V
void PathingEntity::move(jint speed, jint direction) {
    jint tileX = this->movementQueueX[0];
    jint tileY = this->movementQueueY[0];
    if (direction == 0) {
        tileX--;
        tileY++;
    }
    if (this->seqId != -1 && SeqTypeList::get(this->seqId)->movetype == 1) {
        this->seqId = -1;
    }
    if (this->movementQueueSize < 9) {
        this->movementQueueSize++;
    }
    for (jint i = this->movementQueueSize; i > 0; i--) {
        this->movementQueueX[i] = this->movementQueueX[i - 1];
        this->movementQueueY[i] = this->movementQueueY[i - 1];
        this->movementQueueSpeed[i] = this->movementQueueSpeed[i - 1];
    }
    if (direction == 1) {
        tileY++;
    }
    this->movementQueueSpeed[0] = (jbyte)speed;
    if (direction == 2) {
        tileY++;
        tileX++;
    }
    if (direction == 3) {
        tileX--;
    }
    if (direction == 4) {
        tileX++;
    }
    if (direction == 5) {
        tileY--;
        tileX--;
    }
    if (direction == 6) {
        tileY--;
    }
    if (direction == 7) {
        tileY--;
        tileX++;
    }
    this->movementQueueX[0] = tileX;
    this->movementQueueY[0] = tileY;
}

// client!fe.a (BLclient!ak;I)V
void PathingEntity::alignToTerrain(jvm::Ref<Model> model, jint yaw) {
    PathingEntity::terrainRollAngle = 0;
    PathingEntity::terrainPitchAngle = 0;
    PathingEntity::terrainYOffset = 0;
    jvm::Ref<BasType> type = this->getBasType();
    jint alignWidth = type->terrainAlignWidth;
    jint alignDepth = type->terrainAlignDepth;
    if ((alignWidth == 0) || (alignDepth == 0)) {
        return;
    }
    jint sin = MathUtils::sin[yaw];
    jint cos = MathUtils::cos[yaw];
    jint halfWidthNeg = -alignWidth / 2;
    jint halfDepthNeg = -alignDepth / 2;
    jint dy0 = (halfDepthNeg * cos - halfWidthNeg * sin) >> 16;
    jint dx0 = (sin * halfDepthNeg + cos * halfWidthNeg) >> 16;
    jint h0 = SceneGraph::getTileHeight(Player::plane, dx0 + this->xFine, this->yFine + dy0);
    jint halfWidth = alignWidth / 2;
    jint halfDepthNeg2 = -alignDepth / 2;
    jint dx1 = (halfWidth * cos + halfDepthNeg2 * sin) >> 16;
    jint halfDepth = alignDepth / 2;
    jint dy1 = (halfDepthNeg2 * cos - halfWidth * sin) >> 16;
    jint h1 = SceneGraph::getTileHeight(Player::plane, dx1 + this->xFine, this->yFine - -dy1);
    jint halfWidthNeg2 = -alignWidth / 2;
    jint dy2 = (halfDepth * cos - sin * halfWidthNeg2) >> 16;
    jint halfDepth2 = alignDepth / 2;
    jint halfWidth2 = alignWidth / 2;
    jint dx2 = (sin * halfDepth + cos * halfWidthNeg2) >> 16;
    jint dy3 = (halfDepth2 * cos - sin * halfWidth2) >> 16;
    jint dx3 = (sin * halfDepth2 + cos * halfWidth2) >> 16;
    jint h2 = SceneGraph::getTileHeight(Player::plane, this->xFine + dx2, dy2 + this->yFine);
    jint minFront = h1 > h0 ? h0 : h1;
    jint h3 = SceneGraph::getTileHeight(Player::plane, dx3 + this->xFine, dy3 + this->yFine);
    jint minBack = h3 > h2 ? h2 : h3;
    jint minRight = h3 > h1 ? h1 : h3;
    jint minLeft = h2 <= h0 ? h2 : h0;
    PathingEntity::terrainPitchAngle = jvm::d2i((std::atan2((jdouble)(minFront - minBack), (jdouble)alignDepth) * 325.95)) & 0x7FF;
    if (PathingEntity::terrainPitchAngle != 0) {
        model->rotateX(PathingEntity::terrainPitchAngle);
    }
    PathingEntity::terrainRollAngle = jvm::d2i((std::atan2((jdouble)(minLeft - minRight), (jdouble)alignWidth) * 325.95)) & 0x7FF;
    if (PathingEntity::terrainRollAngle != 0) {
        model->rotateZ(PathingEntity::terrainRollAngle);
    }
    PathingEntity::terrainYOffset = h3 + h0;
    if (h2 + h1 < PathingEntity::terrainYOffset) {
        PathingEntity::terrainYOffset = h2 + h1;
    }
    PathingEntity::terrainYOffset = (PathingEntity::terrainYOffset >> 1) - this->tileHeight;
    if (PathingEntity::terrainYOffset != 0) {
        model->translate(0, PathingEntity::terrainYOffset, 0);
    }
}

// client!fe.a (IIII)V
void PathingEntity::addHit(jint type, jint loop, jint damage) {
    for (jint i = 0; i < 4; i++) {
        if (loop >= this->hitVisibleUntil[i]) {
            this->hitDamages[i] = damage;
            this->hitTypes[i] = type;
            this->hitVisibleUntil[i] = loop + 70;
            return;
        }
    }
}

// client!fe.a (Lclient!ak;B)V
void PathingEntity::applyBodyLean(jvm::Ref<Model> model) {
    jvm::Ref<BasType> basType = this->getBasType();
    if (basType->rollTargetAngle == 0 && basType->pitchTargetAngle == 0) {
        return;
    }
    jint targetRoll = 0;
    jint targetPitch = 0;
    if (this->yawAccelerating && this->yawVelocity != 0) {
        targetPitch = basType->pitchTargetAngle;
        if (this->yawVelocity >= 0) {
            targetRoll = basType->rollTargetAngle;
        } else {
            targetRoll = -basType->rollTargetAngle;
        }
    }
    jint stoppingDist = 0;
    jint delta = 0;
    jint maxSpeedDist = 0;
    jint limit = 0;
    if (this->rollTarget != targetRoll) {
        this->rollTarget = targetRoll;
        if (this->rollVelocity > 0 && this->rollAngle < targetRoll) {
            stoppingDist = jvm::idiv(this->rollVelocity * this->rollVelocity, (basType->rollAcceleration * 2));
            delta = targetRoll - this->rollAngle;
            if (stoppingDist <= delta) {
                this->rollAccelerating = true;
                this->rollMidpoint = (targetRoll + this->rollAngle - stoppingDist) / 2;
                maxSpeedDist = jvm::idiv(basType->rollMaxSpeed * basType->rollMaxSpeed, (basType->rollAcceleration * 2));
                limit = targetRoll - maxSpeedDist;
                if (this->rollMidpoint < limit) {
                    this->rollMidpoint = limit;
                }
            } else {
                this->rollAccelerating = false;
            }
        } else if (this->rollVelocity < 0 && this->rollAngle > targetRoll) {
            stoppingDist = jvm::idiv(this->rollVelocity * this->rollVelocity, (basType->rollAcceleration * 2));
            delta = targetRoll - this->rollAngle;
            if (delta >= stoppingDist) {
                this->rollAccelerating = true;
                this->rollMidpoint = (this->rollAngle + stoppingDist + targetRoll) / 2;
                maxSpeedDist = jvm::idiv(basType->rollMaxSpeed * basType->rollMaxSpeed, (basType->rollAcceleration * 2));
                limit = maxSpeedDist + targetRoll;
                if (this->rollMidpoint > limit) {
                    this->rollMidpoint = limit;
                }
            } else {
                this->rollAccelerating = false;
            }
        } else {
            this->rollAccelerating = false;
        }
    }
    if (this->rollVelocity == 0) {
        stoppingDist = this->rollTarget - this->rollAngle;
        if (-basType->rollAcceleration < stoppingDist && basType->rollAcceleration > stoppingDist) {
            this->rollAngle = this->rollTarget;
        } else {
            this->rollAccelerating = true;
            delta = jvm::idiv(basType->rollMaxSpeed * basType->rollMaxSpeed, (basType->rollAcceleration * 2));
            this->rollMidpoint = (this->rollTarget + this->rollAngle) / 2;
            if (stoppingDist >= 0) {
                maxSpeedDist = this->rollTarget - delta;
                this->rollVelocity = basType->rollAcceleration;
                if (maxSpeedDist > this->rollMidpoint) {
                    this->rollMidpoint = maxSpeedDist;
                }
            } else {
                this->rollVelocity = -basType->rollAcceleration;
                maxSpeedDist = delta + this->rollTarget;
                if (this->rollMidpoint > maxSpeedDist) {
                    this->rollMidpoint = maxSpeedDist;
                }
            }
        }
    } else if (this->rollVelocity > 0) {
        if (this->rollAngle >= this->rollMidpoint) {
            this->rollAccelerating = false;
        }
        if (!this->rollAccelerating) {
            this->rollVelocity -= basType->rollAcceleration;
            if (this->rollVelocity < 0) {
                this->rollVelocity = 0;
            }
        } else if (basType->rollMaxSpeed > this->rollVelocity) {
            this->rollVelocity += basType->rollAcceleration;
        }
    } else {
        if (this->rollMidpoint >= this->rollAngle) {
            this->rollAccelerating = false;
        }
        if (!this->rollAccelerating) {
            this->rollVelocity += basType->rollAcceleration;
            if (this->rollVelocity > 0) {
                this->rollVelocity = 0;
            }
        } else if (this->rollVelocity > -basType->rollMaxSpeed) {
            this->rollVelocity -= basType->rollAcceleration;
        }
    }
    this->rollAngle += this->rollVelocity;
    if (this->rollAngle != 0) {
        stoppingDist = (this->rollAngle >> 5) & 0x7FF;
        delta = model->getMinY() / 2;
        model->translate(0, -delta, 0);
        model->rotateZ(stoppingDist);
        model->translate(0, delta, 0);
    }
    if (targetPitch != this->pitchTarget) {
        this->pitchTarget = targetPitch;
        if (this->pitchVelocity > 0 && this->pitchAngle < targetPitch) {
            stoppingDist = jvm::idiv(this->pitchVelocity * this->pitchVelocity, (basType->pitchAcceleration * 2));
            delta = targetPitch - this->pitchAngle;
            if (stoppingDist > delta) {
                this->pitchAccelerating = false;
            } else {
                this->pitchMidpoint = (this->pitchAngle + targetPitch - stoppingDist) / 2;
                this->pitchAccelerating = true;
                maxSpeedDist = jvm::idiv(basType->pitchMaxSpeed * basType->pitchMaxSpeed, (basType->pitchAcceleration * 2));
                limit = targetPitch - maxSpeedDist;
                if (this->pitchMidpoint < limit) {
                    this->pitchMidpoint = limit;
                }
            }
        } else if (this->pitchVelocity < 0 && this->pitchAngle > targetPitch) {
            delta = targetPitch - this->pitchAngle;
            stoppingDist = jvm::idiv(this->pitchVelocity * this->pitchVelocity, (basType->pitchAcceleration * 2));
            if (delta >= stoppingDist) {
                this->pitchMidpoint = (stoppingDist + this->pitchAngle + targetPitch) / 2;
                this->pitchAccelerating = true;
                maxSpeedDist = jvm::idiv(basType->pitchMaxSpeed * basType->pitchMaxSpeed, (basType->pitchAcceleration * 2));
                limit = maxSpeedDist + targetPitch;
                if (limit < this->pitchMidpoint) {
                    this->pitchMidpoint = limit;
                }
            } else {
                this->pitchAccelerating = false;
            }
        } else {
            this->pitchAccelerating = false;
        }
    }
    if (this->pitchVelocity == 0) {
        stoppingDist = this->pitchTarget - this->pitchAngle;
        if (stoppingDist > -basType->pitchAcceleration && basType->pitchAcceleration > stoppingDist) {
            this->pitchAngle = this->pitchTarget;
        } else {
            this->pitchMidpoint = (this->pitchTarget + this->pitchAngle) / 2;
            this->pitchAccelerating = true;
            delta = jvm::idiv(basType->pitchMaxSpeed * basType->pitchMaxSpeed, (basType->pitchAcceleration * 2));
            if (stoppingDist < 0) {
                this->pitchVelocity = -basType->pitchAcceleration;
                maxSpeedDist = delta + this->pitchTarget;
                if (this->pitchMidpoint > maxSpeedDist) {
                    this->pitchMidpoint = maxSpeedDist;
                }
            } else {
                this->pitchVelocity = basType->pitchAcceleration;
                maxSpeedDist = this->pitchTarget - delta;
                if (this->pitchMidpoint < maxSpeedDist) {
                    this->pitchMidpoint = maxSpeedDist;
                }
            }
        }
    } else if (this->pitchVelocity > 0) {
        if (this->pitchAngle >= this->pitchMidpoint) {
            this->pitchAccelerating = false;
        }
        if (!this->pitchAccelerating) {
            this->pitchVelocity -= basType->pitchAcceleration;
            if (this->pitchVelocity < 0) {
                this->pitchVelocity = 0;
            }
        } else if (this->pitchVelocity < basType->pitchMaxSpeed) {
            this->pitchVelocity += basType->pitchAcceleration;
        }
    } else {
        if (this->pitchMidpoint >= this->pitchAngle) {
            this->pitchAccelerating = false;
        }
        if (!this->pitchAccelerating) {
            this->pitchVelocity += basType->pitchAcceleration;
            if (this->pitchVelocity > 0) {
                this->pitchVelocity = 0;
            }
        } else if (-basType->pitchMaxSpeed < this->pitchVelocity) {
            this->pitchVelocity -= basType->pitchAcceleration;
        }
    }
    this->pitchAngle += this->pitchVelocity;
    if (this->pitchAngle != 0) {
        stoppingDist = (this->pitchAngle >> 5) & 0x7FF;
        delta = model->getMinY() / 2;
        model->translate(0, -delta, 0);
        model->rotateX(stoppingDist);
        model->translate(0, delta, 0);
    }
}

// client!fe.c (I)V
void PathingEntity::resetMovementQueue() {
    this->movementQueueSize = 0;
    this->seqMovementSteps = 0;
}

// client!fe.d (I)I
jint PathingEntity::getModelHeight() {
    return this->minY == -32768 ? 200 : -this->minY;
}

// client!fe.a (II)V
void PathingEntity::setSize(jint size) {
    this->size = size;
}

// client!fe.c (B)I
jint PathingEntity::getSize() {
    return this->size;
}

// static initializers, in Java's textual order
void PathingEntity::clinit() {
    ANGLES = jvm::JArray<jint>{768, 1024, 1280, 512, 1536, 256, 0, 1792};
}


} // namespace rt4
