#ifndef RT4_PATHINGENTITY_H
#define RT4_PATHINGENTITY_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class BasType;
class JagString;
class Model;
class ParticleSystem;
class SlotAnimation;

class PathingEntity : public Entity {  // Java abstract class
public:
    static jvm::JArray<int> ANGLES;
    static int terrainRollAngle;
    static int terrainPitchAngle;
    static int terrainYOffset;
    int spotAnimStart{};
    int hitpointsBar{};
    int attachmentY0{};
    int attachmentXFine{};
    int forceMoveStartX{};
    int currentAngle{};
    int atachmentX0{};
    int forceMoveCyclesToDest{};
    jvm::Ref<jvm::JObject> attachment;
    int forceMoveDestY{};
    int spotAnimY{};
    int forceMoveCyclesToStart{};
    jvm::Ref<ParticleSystem> particleSystem;
    int targetAngle{};
    int attachmentY{};
    int attachmentY1{};
    int attachmentX1{};
    int xFine{};
    int forceMoveDestX{};
    int yFine{};
    int tileHeight{};
    int attachmentYFine{};
    int forceMoveStartY{};
    int forceMoveDirection{};
    jvm::JArray<int> movementQueueY;
    int movementSpeed = 0;
    int pitchTarget = 0;
    jvm::JArray<int> hitVisibleUntil;
    jvm::JArray<int> movementQueueX;
    int seqDelayClock = 0;
    int seqId = -1;
    bool pitchAccelerating = false;
    bool yawAccelerating = false;
    int faceX = 0;
    int seqReplayCount = 0;
    int faceY = 0;
    int rollMidpoint = 0;
    int basTypeId = -1;
    int standingTurnCounter = 0;
    int attachmentSetAt = 0;
    jvm::JArray<int8_t> movementQueueSpeed;
    int turnSpeed = 32;
    int faceEntity = -1;
    bool rollAccelerating = false;
    int rollAngle = 0;
    int yawDistanceTraveled = 0;
    int preciseYaw = 0;
    jvm::JArray<jvm::Ref<SlotAnimation> > slotAnimations;
    int chatLoops = 100;
    int attachmentResetAt = 0;
    int hitpointsBarVisibleUntil = -1000;
    int minY = -32768;
    int movementQueueSize = 0;
    int seqDelay = 0;
    int pitchVelocity = 0;
    int spotAnimDelayClock = 0;
    int rollTarget = 0;
    int rollVelocity = 0;
    jvm::JArray<int> hitTypes;
    int spotAnimFrame = 0;
    int preciseTargetYaw = 0;
    int movementCatchupTicks = 0;
    int chatEffect = 0;
    int seqNextFrame = -1;
    bool seqStretches = false;
    int yawDecelThreshold = 0;
    int movementSeqNextFrame = -1;
    int yawVelocity = 0;
    int movementSeqId = -1;
    int pitchAngle = 0;
    int size = 1;
    int movementSeqFrame = 0;
    jvm::JArray<int> hitDamages;
    int seqMovementSteps = 0;
    int pitchMidpoint = 0;
    int movementSeqDelayClock = 0;
    int chatColor = 0;
    int lastSeenLoop = 0;
    int seqFrame = 0;
    jvm::Ref<JagString> chatMessage;
    int spotAnimId = -1;
    int spotAnimNextFrame = -1;

    PathingEntity();
    virtual ~PathingEntity();

    jvm::Ref<BasType> getBasType();
    virtual bool isVisible();
    void teleport(int sizeOffset, int tileX, int tileY, bool teleporting);
    void move(int speed, int direction);
    void alignToTerrain(jvm::Ref<Model> model, int yaw);
    void addHit(int type, int loop, int damage);
    void applyBodyLean(jvm::Ref<Model> model);
    virtual int getBasId() = 0;
    void resetMovementQueue();
    int getModelHeight();
    void setSize(int size);
    virtual int getSize();

    static void clinit();
};

} // namespace rt4

#endif
