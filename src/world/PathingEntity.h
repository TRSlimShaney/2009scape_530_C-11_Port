#ifndef RT4_PATHINGENTITY_H
#define RT4_PATHINGENTITY_H

#include <cstdint>
#include <memory>

#include "config/Animation.h"
#include "core/Object.h"
#include "core/Text.h"
#include "world/Entity.h"

namespace rt4 {

class Client;
class BasType;
class Model;

// A player or an NPC. Places are in 128ths of a tile, and angles in 2048ths of a turn: 0 is to the south
// and 512 to the west.
class PathingEntity : public Entity {
public:
    static const int ANGLES[8];  // for the directions the server sends: from the north-west to the south-east

    PathingEntity();
    ~PathingEntity() override;

    int xFine = 0, yFine = 0;  // of its middle
    int tileHeight = 0;        // of the ground there
    int currentAngle = 0, targetAngle = 0;
    struct Before {
        bool isKnown;
        int x, y;  // in the world
        int angle;
    };
    Before before = {false, 0, 0, 0};  // the last step, for SmoothMotion
    int turnSpeed = 32;
    int size = 1;  // in tiles
    int basTypeId = -1;
    int lastSeenLoop = 0;

    // The way to go. The first step is the last one the server told, where it really is.
    struct Step {
        int x = 0, y = 0;
        int8_t speed = 0;  // SLOW, WALK or RUN
    };
    enum { SLOW, WALK, RUN };
    static const int MAX_STEPS = 10;
    Step steps[MAX_STEPS];
    int stepCount = 0;

    // Moved by something else, such as an obstacle that is climbed
    struct ForcedMove {
        int fromX = 0, fromY = 0, toX = 0, toY = 0;  // tiles
        int start = 0, end = 0;                      // cycles
        int direction = 0;
    };
    ForcedMove forced;

    // What it looks at: an NPC, a player (from 32768) or -1; or a place, in half tiles, or 0, 0
    int faceEntity = -1;
    int faceX = 0, faceY = 0;

    Animation movement, action;
    int stepsBeforeAction = 0;  // that were left when the action began
    Animation parts[BodyPose::PARTS];
    bool stretches = false;  // over other tiles, for drawing in the right order
    struct Spot {
        int id = -1;  // of a SpotAnimType
        int start = 0, height = 0;
        int frame = 0, nextFrame = -1, time = 0;
    };
    Spot spot;  // an animation around it

    struct Hit {
        int type = 0, damage = 0, end = 0;
    };
    Hit hits[4];
    int hitpointsBar = 0;  // of 255
    int hitpointsBarVisibleUntil = -1000;

    Text chatMessage;
    int chatLoops = 100, chatColor = 0, chatEffect = 0;

    // Part of the map that moves with it
    struct Attachment {
        Ref<Entity> entity;
        int start = 0, end = 0;
        int xFine = 0, yFine = 0, height = 0;
        int fromX = 0, fromY = 0, toX = 0, toY = 0;  // the tiles it takes up
    };
    Attachment attachment;

    virtual int getBasId(Client& client) const = 0;
    virtual int getSize(Client& client) const { return size; }
    virtual bool isVisible() const = 0;
    Ref<BasType> getBasType(Client& client) const;
    int getModelHeight() const;
    void forgetHeight() { minY = -32768; }  // until it is drawn again
    int getMinY() override { return minY; }
    void updateModel(Client& client, int, int, int, int, int) override {}

    void step(Client& client, int speed, int direction);
    void teleport(Client& client, int x, int y, bool isJump);  // walks there instead if it's near, unless isJump
    void shift(int x, int y);                  // when the map begins somewhere else
    void stop(Client& client);
    void act(Client& client, int seq, int delay);  // -1 stops it
    void act(Client& client, int partMask, int seq, int delay);
    void showSpot(Client& client, int id, int height, int delay);
    void addHit(Client& client, int type, int damage);

    // For one cycle
    void update(Client& client);
    void walk(Client& client);
    void turn(Client& client);
    void animate(Client& client);

protected:
    int minY = -32768;  // of the model last drawn

    virtual bool turnsAsItWalks() const { return true; }

    // For drawing it
    BodyPose getPose(Client& client, bool isSimple) const;
    // Not in the original: whether a simpler model is enough from the camera, on a console. size: in players
    bool isFarAway(bool mayBe, int x, int height, int y, float size);
    // Nor this: on a PlayStation 2, whether and how it takes turns with others (KeptPose). The same place and size
    void takeTurns(Client& client, BodyPose& pose, int x, int height, int y, float size);
    void lean(Client& client, Model& model);
    struct Slope {
        int pitch = 0, roll = 0, height = 0;
        void apply(Model& model) const;
    };
    Slope slopeAt(Client& client, int yaw) const;
    Ref<Model> getSpotModel(Client& client, const Slope& slope) const;
    static void drawFlat(Client& client, Model& model, int pitchSin, int pitchCos, int yawSin, int yawCos, int x, int height, int y, int level);

private:
    bool wasFar_ = false;
    std::unique_ptr<KeptPose> kept_;
    // Goes from one angle to another ever faster, and slows down in time
    struct Swing {
        int target = 0, angle = 0;
        int velocity = 0;
        int middle = 0;  // where it begins to slow down
        bool isSpeedingUp = false;

        void update(int newTarget, int acceleration, int maxSpeed);
    };
    Swing roll_, pitch_;
    int speed_ = 0;           // for a bas with an acceleration
    int waiting_ = 0;         // for how many cycles it has fallen behind
    int turningTime_ = 0;     // while it stands
    // Turning with an acceleration; angles are in 65536ths
    int yaw_ = 0, yawTarget_ = 0, yawVelocity_ = 0;
    int yawTurned_ = 0, yawMiddle_ = 0;
    bool yawSpeedsUp_ = false;
    struct {
        int dx, dy, angle;
    } looked_ = {0, 0, 0};  // from what lookAt() had last, and the angle for that

    bool isSelf(Client& client) const;
    void playSound(Client& client, const Ref<SeqType>& seq, int frame) const;
    void moveForced(Client& client);
    void lookAt(int x, int y);
    void face();
    void turnSmoothly(const BasType& bas);
    void animateMovement(Client& client);
    void animateSpot(Client& client);
};

} // namespace rt4

#endif
