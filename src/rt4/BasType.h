#ifndef RT4_BASTYPE_H
#define RT4_BASTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class BasType : public jvm::JObject {
public:
    static jvm::Ref<BasType> DEFAULT;
    jvm::JArray<jvm::JArray<int> > modelRotateTranslate;
    int standingCCWTurn = -1;
    int idleAnimationId = -1;
    int runCCWTurnAnimationId = -1;
    int pitchTargetAngle = 0;
    int slowWalkFullTurnAnimationId = -1;
    int yawMaxSpeed = 0;
    int terrainAlignDepth = 0;
    int slowWalkCWTurnAnimationId = -1;
    int runFullTurnAnimationId = -1;
    int rollAcceleration = 0;
    int walkCWTurnAnimationId = -1;
    int walkFullTurnAnimationId = -1;
    int movementAcceleration = -1;
    int walkAnimation = -1;
    int terrainAlignWidth = 0;
    int runCWTurnAnimationId = -1;
    int yawAcceleration = 0;
    int pitchAcceleration = 0;
    int slowWalkAnimationId = -1;
    int rollMaxSpeed = 0;
    int runAnimationId = -1;
    int slowWalkCCWTurnAnimationId = -1;
    int pitchMaxSpeed = 0;
    int walkCCWTurnAnimationId = -1;
    int standingCWTurn = -1;
    int rollTargetAngle = 0;

    BasType();
    virtual ~BasType();

    void postDecode();
    void decode(jvm::Ref<Buffer> buffer);
    void decode(int opcode, jvm::Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
