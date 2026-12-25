#include "rt4/BasType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<BasType> BasType::DEFAULT;

BasType::BasType() {
}

BasType::~BasType() {
}

void BasType::postDecode() {
}

void BasType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer);
    }
}

void BasType::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 1) {
        idleAnimationId = buffer->g2();
        walkAnimation = buffer->g2();
        if (walkAnimation == 65535) {
            walkAnimation = -1;
        }
        if (idleAnimationId == 65535) {
            idleAnimationId = -1;
        }
    } else if (opcode == 2) {
        slowWalkAnimationId = buffer->g2();
    } else if (opcode == 3) {
        slowWalkFullTurnAnimationId = buffer->g2();
    } else if (opcode == 4) {
        slowWalkCCWTurnAnimationId = buffer->g2();
    } else if (opcode == 5) {
        slowWalkCWTurnAnimationId = buffer->g2();
    } else if (opcode == 6) {
        runAnimationId = buffer->g2();
    } else if (opcode == 7) {
        runFullTurnAnimationId = buffer->g2();
    } else if (opcode == 8) {
        runCCWTurnAnimationId = buffer->g2();
    } else if (opcode == 9) {
        runCWTurnAnimationId = buffer->g2();
    } else if (opcode == 26) {
        terrainAlignWidth = (int)(int16_t)(buffer->g1() * 4);
        terrainAlignDepth = (int)(int16_t)(buffer->g1() * 4);
    } else if (opcode == 27) {
        if (modelRotateTranslate == nullptr) {
            modelRotateTranslate = jvm::JArray<jvm::JArray<int> >(12);
        }
        int bodyId = buffer->g1();
        modelRotateTranslate[bodyId] = jvm::JArray<int>(6);
        for (int type = 0; type < 6; type++) {
            modelRotateTranslate[bodyId][type] = buffer->g2b();
        }
    } else if (opcode == 29) {
        yawAcceleration = buffer->g1();
    } else if (opcode == 30) {
        yawMaxSpeed = buffer->g2();
    } else if (opcode == 31) {
        rollAcceleration = buffer->g1();
    } else if (opcode == 32) {
        rollMaxSpeed = buffer->g2();
    } else if (opcode == 33) {
        rollTargetAngle = buffer->g2b();
    } else if (opcode == 34) {
        pitchAcceleration = buffer->g1();
    } else if (opcode == 35) {
        pitchMaxSpeed = buffer->g2();
    } else if (opcode == 36) {
        pitchTargetAngle = buffer->g2b();
    } else if (opcode == 37) {
        movementAcceleration = buffer->g1();
    } else if (opcode == 38) {
        standingCCWTurn = buffer->g2();
    } else if (opcode == 39) {
        standingCWTurn = buffer->g2();
    } else if (opcode == 40) {
        walkFullTurnAnimationId = buffer->g2();
    } else if (opcode == 41) {
        walkCCWTurnAnimationId = buffer->g2();
    } else if (opcode == 42) {
        walkCWTurnAnimationId = buffer->g2();
    } else if (opcode == 43) {
        buffer->g2();
    } else if (opcode == 44) {
        buffer->g2();
    } else if (opcode == 45) {
        buffer->g2();
    }
}

// static initializers, in Java's textual order
void BasType::clinit() {
    DEFAULT = jvm::jnew<BasType>();
}

} // namespace rt4
