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

jvm::JArray<int> PathingEntity::ANGLES;
int PathingEntity::terrainRollAngle = 0;
int PathingEntity::terrainPitchAngle = 0;
int PathingEntity::terrainYOffset = 0;

PathingEntity::PathingEntity() {
    movementQueueY = jvm::JArray<int>(10);
    hitVisibleUntil = jvm::JArray<int>(4);
    movementQueueX = jvm::JArray<int>(10);
    movementQueueSpeed = jvm::JArray<int8_t>(10);
    slotAnimations = jvm::JArray<jvm::Ref<SlotAnimation> >(12);
    hitTypes = jvm::JArray<int>(4);
    hitDamages = jvm::JArray<int>(4);
}

PathingEntity::~PathingEntity() {
}

jvm::Ref<BasType> PathingEntity::getBasType() {
    int basId = getBasId();
    return basId == -1 ? BasType::DEFAULT : BasTypeList::get(basId);
}

bool PathingEntity::isVisible() {
    return false;
}

void PathingEntity::teleport(int sizeOffset, int tileX, int tileY, bool teleporting) {
    if (seqId != -1 && SeqTypeList::get(seqId)->movetype == 1) {
        seqId = -1;
    }
    if (!teleporting) {
        int dx = tileX - movementQueueX[0];
        int dy = tileY - movementQueueY[0];
        if (dx >= -8 && dx <= 8 && dy >= -8 && dy <= 8) {
            if (movementQueueSize < 9) {
                movementQueueSize++;
            }
            for (int i = movementQueueSize; i > 0; i--) {
                movementQueueX[i] = movementQueueX[i - 1];
                movementQueueY[i] = movementQueueY[i - 1];
                movementQueueSpeed[i] = movementQueueSpeed[i - 1];
            }
            movementQueueSpeed[0] = (int8_t)1;
            movementQueueX[0] = tileX;
            movementQueueY[0] = tileY;
            return;
        }
    }
    movementCatchupTicks = 0;
    movementQueueX[0] = tileX;
    movementQueueY[0] = tileY;
    movementQueueSize = 0;
    seqMovementSteps = 0;
    yFine = sizeOffset * 64 + movementQueueY[0] * 128;
    xFine = sizeOffset * 64 + movementQueueX[0] * 128;
    if (GlRenderer::enabled && static_cast<const jvm::JObject*>(PlayerList::self.get()) == static_cast<const jvm::JObject*>(this)) {
        FogManager::setInstantFade();
    }
}

void PathingEntity::move(int speed, int direction) {
    int tileX = movementQueueX[0];
    int tileY = movementQueueY[0];
    if (direction == 0) {
        tileX--;
        tileY++;
    }
    if (seqId != -1 && SeqTypeList::get(seqId)->movetype == 1) {
        seqId = -1;
    }
    if (movementQueueSize < 9) {
        movementQueueSize++;
    }
    for (int i = movementQueueSize; i > 0; i--) {
        movementQueueX[i] = movementQueueX[i - 1];
        movementQueueY[i] = movementQueueY[i - 1];
        movementQueueSpeed[i] = movementQueueSpeed[i - 1];
    }
    if (direction == 1) {
        tileY++;
    }
    movementQueueSpeed[0] = (int8_t)speed;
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
    movementQueueX[0] = tileX;
    movementQueueY[0] = tileY;
}

void PathingEntity::alignToTerrain(jvm::Ref<Model> model, int yaw) {
    terrainRollAngle = 0;
    terrainPitchAngle = 0;
    terrainYOffset = 0;
    jvm::Ref<BasType> type = getBasType();
    int alignWidth = type->terrainAlignWidth;
    int alignDepth = type->terrainAlignDepth;
    if ((alignWidth == 0) || (alignDepth == 0)) {
        return;
    }
    int sin = MathUtils::sin[yaw];
    int cos = MathUtils::cos[yaw];
    int halfWidthNeg = -alignWidth / 2;
    int halfDepthNeg = -alignDepth / 2;
    int dy0 = (halfDepthNeg * cos - halfWidthNeg * sin) >> 16;
    int dx0 = (sin * halfDepthNeg + cos * halfWidthNeg) >> 16;
    int h0 = SceneGraph::getTileHeight(Player::plane, dx0 + xFine, yFine + dy0);
    int halfWidth = alignWidth / 2;
    int halfDepthNeg2 = -alignDepth / 2;
    int dx1 = (halfWidth * cos + halfDepthNeg2 * sin) >> 16;
    int halfDepth = alignDepth / 2;
    int dy1 = (halfDepthNeg2 * cos - halfWidth * sin) >> 16;
    int h1 = SceneGraph::getTileHeight(Player::plane, dx1 + xFine, yFine - -dy1);
    int halfWidthNeg2 = -alignWidth / 2;
    int dy2 = (halfDepth * cos - sin * halfWidthNeg2) >> 16;
    int halfDepth2 = alignDepth / 2;
    int halfWidth2 = alignWidth / 2;
    int dx2 = (sin * halfDepth + cos * halfWidthNeg2) >> 16;
    int dy3 = (halfDepth2 * cos - sin * halfWidth2) >> 16;
    int dx3 = (sin * halfDepth2 + cos * halfWidth2) >> 16;
    int h2 = SceneGraph::getTileHeight(Player::plane, xFine + dx2, dy2 + yFine);
    int minFront = h1 > h0 ? h0 : h1;
    int h3 = SceneGraph::getTileHeight(Player::plane, dx3 + xFine, dy3 + yFine);
    int minBack = h3 > h2 ? h2 : h3;
    int minRight = h3 > h1 ? h1 : h3;
    int minLeft = h2 <= h0 ? h2 : h0;
    terrainPitchAngle = jvm::d2i((std::atan2((double)(minFront - minBack), (double)alignDepth) * 325.95)) & 0x7FF;
    if (terrainPitchAngle != 0) {
        model->rotateX(terrainPitchAngle);
    }
    terrainRollAngle = jvm::d2i((std::atan2((double)(minLeft - minRight), (double)alignWidth) * 325.95)) & 0x7FF;
    if (terrainRollAngle != 0) {
        model->rotateZ(terrainRollAngle);
    }
    terrainYOffset = h3 + h0;
    if (h2 + h1 < terrainYOffset) {
        terrainYOffset = h2 + h1;
    }
    terrainYOffset = (terrainYOffset >> 1) - tileHeight;
    if (terrainYOffset != 0) {
        model->translate(0, terrainYOffset, 0);
    }
}

void PathingEntity::addHit(int type, int loop, int damage) {
    for (int i = 0; i < 4; i++) {
        if (loop >= hitVisibleUntil[i]) {
            hitDamages[i] = damage;
            hitTypes[i] = type;
            hitVisibleUntil[i] = loop + 70;
            return;
        }
    }
}

void PathingEntity::applyBodyLean(jvm::Ref<Model> model) {
    jvm::Ref<BasType> basType = getBasType();
    if (basType->rollTargetAngle == 0 && basType->pitchTargetAngle == 0) {
        return;
    }
    int targetRoll = 0;
    int targetPitch = 0;
    if (yawAccelerating && yawVelocity != 0) {
        targetPitch = basType->pitchTargetAngle;
        if (yawVelocity >= 0) {
            targetRoll = basType->rollTargetAngle;
        } else {
            targetRoll = -basType->rollTargetAngle;
        }
    }
    int stoppingDist = 0;
    int delta = 0;
    int maxSpeedDist = 0;
    int limit = 0;
    if (rollTarget != targetRoll) {
        rollTarget = targetRoll;
        if (rollVelocity > 0 && rollAngle < targetRoll) {
            stoppingDist = jvm::idiv(rollVelocity * rollVelocity, (basType->rollAcceleration * 2));
            delta = targetRoll - rollAngle;
            if (stoppingDist <= delta) {
                rollAccelerating = true;
                rollMidpoint = (targetRoll + rollAngle - stoppingDist) / 2;
                maxSpeedDist = jvm::idiv(basType->rollMaxSpeed * basType->rollMaxSpeed, (basType->rollAcceleration * 2));
                limit = targetRoll - maxSpeedDist;
                if (rollMidpoint < limit) {
                    rollMidpoint = limit;
                }
            } else {
                rollAccelerating = false;
            }
        } else if (rollVelocity < 0 && rollAngle > targetRoll) {
            stoppingDist = jvm::idiv(rollVelocity * rollVelocity, (basType->rollAcceleration * 2));
            delta = targetRoll - rollAngle;
            if (delta >= stoppingDist) {
                rollAccelerating = true;
                rollMidpoint = (rollAngle + stoppingDist + targetRoll) / 2;
                maxSpeedDist = jvm::idiv(basType->rollMaxSpeed * basType->rollMaxSpeed, (basType->rollAcceleration * 2));
                limit = maxSpeedDist + targetRoll;
                if (rollMidpoint > limit) {
                    rollMidpoint = limit;
                }
            } else {
                rollAccelerating = false;
            }
        } else {
            rollAccelerating = false;
        }
    }
    if (rollVelocity == 0) {
        stoppingDist = rollTarget - rollAngle;
        if (-basType->rollAcceleration < stoppingDist && basType->rollAcceleration > stoppingDist) {
            rollAngle = rollTarget;
        } else {
            rollAccelerating = true;
            delta = jvm::idiv(basType->rollMaxSpeed * basType->rollMaxSpeed, (basType->rollAcceleration * 2));
            rollMidpoint = (rollTarget + rollAngle) / 2;
            if (stoppingDist >= 0) {
                maxSpeedDist = rollTarget - delta;
                rollVelocity = basType->rollAcceleration;
                if (maxSpeedDist > rollMidpoint) {
                    rollMidpoint = maxSpeedDist;
                }
            } else {
                rollVelocity = -basType->rollAcceleration;
                maxSpeedDist = delta + rollTarget;
                if (rollMidpoint > maxSpeedDist) {
                    rollMidpoint = maxSpeedDist;
                }
            }
        }
    } else if (rollVelocity > 0) {
        if (rollAngle >= rollMidpoint) {
            rollAccelerating = false;
        }
        if (!rollAccelerating) {
            rollVelocity -= basType->rollAcceleration;
            if (rollVelocity < 0) {
                rollVelocity = 0;
            }
        } else if (basType->rollMaxSpeed > rollVelocity) {
            rollVelocity += basType->rollAcceleration;
        }
    } else {
        if (rollMidpoint >= rollAngle) {
            rollAccelerating = false;
        }
        if (!rollAccelerating) {
            rollVelocity += basType->rollAcceleration;
            if (rollVelocity > 0) {
                rollVelocity = 0;
            }
        } else if (rollVelocity > -basType->rollMaxSpeed) {
            rollVelocity -= basType->rollAcceleration;
        }
    }
    rollAngle += rollVelocity;
    if (rollAngle != 0) {
        stoppingDist = (rollAngle >> 5) & 0x7FF;
        delta = model->getMinY() / 2;
        model->translate(0, -delta, 0);
        model->rotateZ(stoppingDist);
        model->translate(0, delta, 0);
    }
    if (targetPitch != pitchTarget) {
        pitchTarget = targetPitch;
        if (pitchVelocity > 0 && pitchAngle < targetPitch) {
            stoppingDist = jvm::idiv(pitchVelocity * pitchVelocity, (basType->pitchAcceleration * 2));
            delta = targetPitch - pitchAngle;
            if (stoppingDist > delta) {
                pitchAccelerating = false;
            } else {
                pitchMidpoint = (pitchAngle + targetPitch - stoppingDist) / 2;
                pitchAccelerating = true;
                maxSpeedDist = jvm::idiv(basType->pitchMaxSpeed * basType->pitchMaxSpeed, (basType->pitchAcceleration * 2));
                limit = targetPitch - maxSpeedDist;
                if (pitchMidpoint < limit) {
                    pitchMidpoint = limit;
                }
            }
        } else if (pitchVelocity < 0 && pitchAngle > targetPitch) {
            delta = targetPitch - pitchAngle;
            stoppingDist = jvm::idiv(pitchVelocity * pitchVelocity, (basType->pitchAcceleration * 2));
            if (delta >= stoppingDist) {
                pitchMidpoint = (stoppingDist + pitchAngle + targetPitch) / 2;
                pitchAccelerating = true;
                maxSpeedDist = jvm::idiv(basType->pitchMaxSpeed * basType->pitchMaxSpeed, (basType->pitchAcceleration * 2));
                limit = maxSpeedDist + targetPitch;
                if (limit < pitchMidpoint) {
                    pitchMidpoint = limit;
                }
            } else {
                pitchAccelerating = false;
            }
        } else {
            pitchAccelerating = false;
        }
    }
    if (pitchVelocity == 0) {
        stoppingDist = pitchTarget - pitchAngle;
        if (stoppingDist > -basType->pitchAcceleration && basType->pitchAcceleration > stoppingDist) {
            pitchAngle = pitchTarget;
        } else {
            pitchMidpoint = (pitchTarget + pitchAngle) / 2;
            pitchAccelerating = true;
            delta = jvm::idiv(basType->pitchMaxSpeed * basType->pitchMaxSpeed, (basType->pitchAcceleration * 2));
            if (stoppingDist < 0) {
                pitchVelocity = -basType->pitchAcceleration;
                maxSpeedDist = delta + pitchTarget;
                if (pitchMidpoint > maxSpeedDist) {
                    pitchMidpoint = maxSpeedDist;
                }
            } else {
                pitchVelocity = basType->pitchAcceleration;
                maxSpeedDist = pitchTarget - delta;
                if (pitchMidpoint < maxSpeedDist) {
                    pitchMidpoint = maxSpeedDist;
                }
            }
        }
    } else if (pitchVelocity > 0) {
        if (pitchAngle >= pitchMidpoint) {
            pitchAccelerating = false;
        }
        if (!pitchAccelerating) {
            pitchVelocity -= basType->pitchAcceleration;
            if (pitchVelocity < 0) {
                pitchVelocity = 0;
            }
        } else if (pitchVelocity < basType->pitchMaxSpeed) {
            pitchVelocity += basType->pitchAcceleration;
        }
    } else {
        if (pitchMidpoint >= pitchAngle) {
            pitchAccelerating = false;
        }
        if (!pitchAccelerating) {
            pitchVelocity += basType->pitchAcceleration;
            if (pitchVelocity > 0) {
                pitchVelocity = 0;
            }
        } else if (-basType->pitchMaxSpeed < pitchVelocity) {
            pitchVelocity -= basType->pitchAcceleration;
        }
    }
    pitchAngle += pitchVelocity;
    if (pitchAngle != 0) {
        stoppingDist = (pitchAngle >> 5) & 0x7FF;
        delta = model->getMinY() / 2;
        model->translate(0, -delta, 0);
        model->rotateX(stoppingDist);
        model->translate(0, delta, 0);
    }
}

void PathingEntity::resetMovementQueue() {
    movementQueueSize = 0;
    seqMovementSteps = 0;
}

int PathingEntity::getModelHeight() {
    return minY == -32768 ? 200 : -minY;
}

void PathingEntity::setSize(int size) {
    this->size = size;
}

int PathingEntity::getSize() {
    return size;
}

// static initializers, in Java's textual order
void PathingEntity::clinit() {
    ANGLES = jvm::JArray<int>{768, 1024, 1280, 512, 1536, 256, 0, 1792};
}

} // namespace rt4
