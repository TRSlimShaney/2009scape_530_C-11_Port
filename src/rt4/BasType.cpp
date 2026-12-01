// rt4/BasType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/BasType.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BasType ---------------------------------------------------------------

jvm::Ref<BasType> BasType::DEFAULT;

BasType::BasType() {
}

BasType::~BasType() {
}

// client!ck.a (I)V
void BasType::postDecode() {
}

// client!ck.a (ILclient!wa;)V
void BasType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buffer);
    }
}

// client!ck.a (IBLclient!wa;)V
void BasType::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 1) {
        this->idleAnimationId = buffer->g2();
        this->walkAnimation = buffer->g2();
        if (this->walkAnimation == 65535) {
            this->walkAnimation = -1;
        }
        if (this->idleAnimationId == 65535) {
            this->idleAnimationId = -1;
        }
    } else if (opcode == 2) {
        this->slowWalkAnimationId = buffer->g2();
    } else if (opcode == 3) {
        this->slowWalkFullTurnAnimationId = buffer->g2();
    } else if (opcode == 4) {
        this->slowWalkCCWTurnAnimationId = buffer->g2();
    } else if (opcode == 5) {
        this->slowWalkCWTurnAnimationId = buffer->g2();
    } else if (opcode == 6) {
        this->runAnimationId = buffer->g2();
    } else if (opcode == 7) {
        this->runFullTurnAnimationId = buffer->g2();
    } else if (opcode == 8) {
        this->runCCWTurnAnimationId = buffer->g2();
    } else if (opcode == 9) {
        this->runCWTurnAnimationId = buffer->g2();
    } else if (opcode == 26) {
        this->terrainAlignWidth = (jint)(jshort)(buffer->g1() * 4);
        this->terrainAlignDepth = (jint)(jshort)(buffer->g1() * 4);
    } else if (opcode == 27) {
        if (this->modelRotateTranslate == nullptr) {
            this->modelRotateTranslate = jvm::JArray<jvm::JArray<jint> >(12);
        }
        jint bodyId = buffer->g1();
        this->modelRotateTranslate[bodyId] = jvm::JArray<jint>(6);
        for (jint type = 0; type < 6; type++) {
            this->modelRotateTranslate[bodyId][type] = buffer->g2b();
        }
    } else if (opcode == 29) {
        this->yawAcceleration = buffer->g1();
    } else if (opcode == 30) {
        this->yawMaxSpeed = buffer->g2();
    } else if (opcode == 31) {
        this->rollAcceleration = buffer->g1();
    } else if (opcode == 32) {
        this->rollMaxSpeed = buffer->g2();
    } else if (opcode == 33) {
        this->rollTargetAngle = buffer->g2b();
    } else if (opcode == 34) {
        this->pitchAcceleration = buffer->g1();
    } else if (opcode == 35) {
        this->pitchMaxSpeed = buffer->g2();
    } else if (opcode == 36) {
        this->pitchTargetAngle = buffer->g2b();
    } else if (opcode == 37) {
        this->movementAcceleration = buffer->g1();
    } else if (opcode == 38) {
        this->standingCCWTurn = buffer->g2();
    } else if (opcode == 39) {
        this->standingCWTurn = buffer->g2();
    } else if (opcode == 40) {
        this->walkFullTurnAnimationId = buffer->g2();
    } else if (opcode == 41) {
        this->walkCCWTurnAnimationId = buffer->g2();
    } else if (opcode == 42) {
        this->walkCWTurnAnimationId = buffer->g2();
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
