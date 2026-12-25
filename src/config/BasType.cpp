#include "config/BasType.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<BasType> BasType::DEFAULT;

void BasType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        idleAnimationId = buffer.g2();
        walkAnimation = buffer.g2();
        if (walkAnimation == 65535) {
            walkAnimation = -1;
        }
        if (idleAnimationId == 65535) {
            idleAnimationId = -1;
        }
    } else if (field == 2) {
        slowWalkAnimationId = buffer.g2();
    } else if (field == 3) {
        slowWalkFullTurnAnimationId = buffer.g2();
    } else if (field == 4) {
        slowWalkCCWTurnAnimationId = buffer.g2();
    } else if (field == 5) {
        slowWalkCWTurnAnimationId = buffer.g2();
    } else if (field == 6) {
        runAnimationId = buffer.g2();
    } else if (field == 7) {
        runFullTurnAnimationId = buffer.g2();
    } else if (field == 8) {
        runCCWTurnAnimationId = buffer.g2();
    } else if (field == 9) {
        runCWTurnAnimationId = buffer.g2();
    } else if (field == 26) {
        terrainAlignWidth = (int)(int16_t)(buffer.g1() * 4);
        terrainAlignDepth = (int)(int16_t)(buffer.g1() * 4);
    } else if (field == 27) {
        if (modelRotateTranslate == nullptr) {
            modelRotateTranslate = Array<Array<int>>(12);
        }
        int bodyId = buffer.g1();
        modelRotateTranslate[bodyId] = Array<int>(6);
        for (int type = 0; type < 6; type++) {
            modelRotateTranslate[bodyId][type] = buffer.g2b();
        }
    } else if (field == 29) {
        yawAcceleration = buffer.g1();
    } else if (field == 30) {
        yawMaxSpeed = buffer.g2();
    } else if (field == 31) {
        rollAcceleration = buffer.g1();
    } else if (field == 32) {
        rollMaxSpeed = buffer.g2();
    } else if (field == 33) {
        rollTargetAngle = buffer.g2b();
    } else if (field == 34) {
        pitchAcceleration = buffer.g1();
    } else if (field == 35) {
        pitchMaxSpeed = buffer.g2();
    } else if (field == 36) {
        pitchTargetAngle = buffer.g2b();
    } else if (field == 37) {
        movementAcceleration = buffer.g1();
    } else if (field == 38) {
        standingCCWTurn = buffer.g2();
    } else if (field == 39) {
        standingCWTurn = buffer.g2();
    } else if (field == 40) {
        walkFullTurnAnimationId = buffer.g2();
    } else if (field == 41) {
        walkCCWTurnAnimationId = buffer.g2();
    } else if (field == 42) {
        walkCWTurnAnimationId = buffer.g2();
    } else if (field == 43) {
        buffer.g2();
    } else if (field == 44) {
        buffer.g2();
    } else if (field == 45) {
        buffer.g2();
    }
}

void BasType::clinit() {
    DEFAULT = makeRef<BasType>();
}

} // namespace rt4
