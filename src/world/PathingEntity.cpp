#include "world/PathingEntity.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "audio/SoundPlayer.h"
#include "client/Client.h"
#include "config/BasType.h"
#include "config/BasTypeList.h"
#include "config/ConsoleProfile.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "core/Arithmetic.h"
#include "core/MathUtils.h"
#include "core/Object.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/PartPoser.h"
#include "graphics/Rasteriser.h"
#include "ui/GameView.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

const int PathingEntity::ANGLES[8] = {768, 1024, 1280, 512, 1536, 256, 0, 1792};

PathingEntity::PathingEntity() = default;
PathingEntity::~PathingEntity() = default;

bool PathingEntity::isSelf(Client& client) const { return static_cast<const Object*>(this) == static_cast<const Object*>(client.players.self.get()); }

Ref<BasType> PathingEntity::getBasType(Client& client) const {
    const int id = getBasId(client);
    return id == -1 ? client.basTypes.standard : client.basTypes.get(id);
}

int PathingEntity::getModelHeight() const { return minY == -32768 ? 200 : -minY; }

void PathingEntity::playSound(Client& client, const Ref<SeqType>& seq, int frame) const { client.soundPlayer.playSeqSound(yFine, seq, xFine, isSelf(client), frame); }

// ---- What the server tells ------------------------------------------------------------------

void PathingEntity::step(Client& client, int speed, int direction) {
    static const int X[] = {-1, 0, 1, -1, 1, -1, 0, 1}, Y[] = {1, 1, 1, 0, 0, -1, -1, -1};
    if (action.id != -1 && client.seqTypes.get(action.id)->movetype == 1) action.id = -1;
    if (stepCount < MAX_STEPS - 1) stepCount++;
    for (int i = stepCount; i > 0; i--) steps[i] = steps[i - 1];
    steps[0].x += X[direction];
    steps[0].y += Y[direction];
    steps[0].speed = (int8_t)speed;
}

void PathingEntity::teleport(Client& client, int x, int y, bool isJump) {
    if (action.id != -1 && client.seqTypes.get(action.id)->movetype == 1) action.id = -1;
    if (!isJump && std::abs(x - steps[0].x) <= 8 && std::abs(y - steps[0].y) <= 8) {
        if (stepCount < MAX_STEPS - 1) stepCount++;
        for (int i = stepCount; i > 0; i--) steps[i] = steps[i - 1];
        steps[0].x = x;
        steps[0].y = y;
        steps[0].speed = WALK;
        return;
    }
    waiting_ = 0;
    steps[0].x = x;
    steps[0].y = y;
    stop(client);
    if (client.gl.enabled && isSelf(client)) client.atmosphere.finishFade();
}

// Puts it where it really is.
void PathingEntity::stop(Client& client) {
    xFine = steps[0].x * 128 + getSize(client) * 64;
    yFine = steps[0].y * 128 + getSize(client) * 64;
    stepCount = 0;
    stepsBeforeAction = 0;
}

void PathingEntity::shift(int x, int y) {
    for (Step& step : steps) {
        step.x += x;
        step.y += y;
    }
    xFine += x * 128;
    yFine += y * 128;
}

void PathingEntity::act(Client& client, int seq, int delay) {
    if (seq != -1 && seq == action.id) {
        const Ref<SeqType> type = client.seqTypes.get(seq);
        if (type->exactmove == 1) {
            action.start(seq, delay);
            playSound(client, type, 0);
        } else if (type->exactmove == 2) {
            action.replays = 0;
        }
        return;
    }
    if (seq != -1 && action.id != -1 && client.seqTypes.get(seq)->priority < client.seqTypes.get(action.id)->priority) return;
    action.start(seq, delay);
    stepsBeforeAction = stepCount;
    if (seq != -1) playSound(client, client.seqTypes.get(seq), 0);
}

void PathingEntity::act(Client& client, int partMask, int seq, int delay) {
    for (int i = 0; i < BodyPose::PARTS; i++) {
        if ((partMask >> i & 1) == 0) continue;
        Animation& part = parts[i];
        if (seq == -1) {
            part.id = -1;
            continue;
        }
        const Ref<SeqType> type = client.seqTypes.get(seq);
        if (part.id == seq && type->exactmove != 0 && type->exactmove != 1) {
            if (type->exactmove == 2) part.replays = 0;
            continue;
        }
        if (part.id != -1 && part.id != seq && type->priority < client.seqTypes.get(part.id)->priority) continue;
        part.start(seq, delay);
        playSound(client, type, 0);
    }
}

void PathingEntity::showSpot(Client& client, int id, int height, int delay) {
    const auto priorityOf = [&client](int spotId) { return client.seqTypes.get(client.spotAnimTypes.get(spotId)->seqId)->priority; };
    if (id != -1 && spot.id != -1 && priorityOf(id) < priorityOf(spot.id)) return;
    spot.id = id;
    spot.start = client.cycle + delay;
    spot.height = height;
    spot.frame = delay > 0 ? -1 : 0;
    spot.nextFrame = 1;
    spot.time = 0;
    if (id == -1 || delay != 0) return;
    const int seq = client.spotAnimTypes.get(id)->seqId;
    if (seq == -1) return;
    const Ref<SeqType> type = client.seqTypes.get(seq);
    if (!type->frames.empty()) playSound(client, type, 0);
}

void PathingEntity::addHit(Client& client, int type, int damage) {
    for (Hit& hit : hits) {
        if (client.cycle < hit.end) continue;
        hit.type = type;
        hit.damage = damage;
        hit.end = client.cycle + 70;
        return;
    }
}

// ---- Moving ---------------------------------------------------------------------------------

void PathingEntity::update(Client& client) {
    if (client.cycle <= forced.end || client.cycle < forced.start) moveForced(client);
    else walk(client);
    // The player stays away from the edges, where there is no map to see.
    const int edge = isSelf(client) ? 12 * 128 : 128, end = 104 * 128 - edge;
    if (xFine < edge || yFine < edge || xFine >= end || yFine >= end) {
        action.id = -1;
        spot.id = -1;
        forced.start = forced.end = 0;
        stop(client);
    }
    turn(client);
    animate(client);
}

void PathingEntity::moveForced(Client& client) {
    static const int TARGETS[] = {1024, 1536, 0, 512};
    const int half = getSize(client) * 64;
    const int fromX = forced.fromX * 128 + half, fromY = forced.fromY * 128 + half;
    const bool isUnderWay = client.cycle >= forced.start;
    if (!isUnderWay) {
        const int left = forced.start - client.cycle;
        xFine += divide(fromX - xFine, left);
        yFine += divide(fromY - yFine, left);
    } else if (client.cycle == forced.end || action.id == -1 || action.delay != 0 || action.time + 1 > client.seqTypes.get(action.id)->frameDelay.at(action.frame)) {
        const int duration = forced.end - forced.start, passed = client.cycle - forced.start;
        xFine = divide((forced.toX * 128 + half) * passed + fromX * (duration - passed), duration);
        yFine = divide((forced.toY * 128 + half) * passed + fromY * (duration - passed), duration);
    }
    waiting_ = 0;
    if (forced.direction >= 0 && forced.direction < 4) targetAngle = TARGETS[forced.direction];
    if (isUnderWay) currentAngle = targetAngle;
}

void PathingEntity::walk(Client& client) {
    const Ref<BasType> bas = getBasType(client);
    movement.id = bas->idle;
    if (stepCount == 0) {
        waiting_ = 0;
        return;
    }
    if (action.id != -1 && action.delay == 0) {
        const Ref<SeqType> seq = client.seqTypes.get(action.id);
        if (stepsBeforeAction > 0 ? seq->looptype == 0 : seq->movetype == 0) {
            waiting_++;
            return;
        }
    }
    const Step next = steps[stepCount - 1];
    const int toX = next.x * 128 + getSize(client) * 64, toY = next.y * 128 + getSize(client) * 64;
    const int left = toX - xFine, up = toY - yFine;
    if (left > 256 || left < -256 || up > 256 || up < -256) {
        xFine = toX;
        yFine = toY;
        return;
    }
    if (left != 0 || up != 0) {
        static const int TARGETS[3][3] = {{256, 512, 768}, {0, 0, 1024}, {1792, 1536, 1280}};
        targetAngle = TARGETS[(left > 0) - (left < 0) + 1][(up > 0) - (up < 0) + 1];
    }

    // The animation, for the way it goes from the way it looks
    int off = (targetAngle - currentAngle) & 2047;
    if (off > 1024) off -= 2048;
    int seq = bas->walk.back;
    if (off >= -256 && off <= 256) seq = bas->walk.ahead;
    else if (off >= 256 && off < 768) seq = bas->walk.right;
    else if (off >= -768 && off <= -256) seq = bas->walk.left;
    movement.id = seq == -1 ? bas->walk.ahead : seq;

    // The more steps are waiting, the faster it goes.
    const bool turns = turnsAsItWalks();
    const int behind = turns ? stepCount - 1 : stepCount;
    int speed = turns && currentAngle != targetAngle && faceEntity == -1 && turnSpeed != 0 ? 2 : 4;
    if (behind > 1) speed = 6;
    if (behind > 2) speed = 8;
    if (waiting_ > 0 && stepCount > 1) {
        speed = 8;
        waiting_--;
    }
    if (next.speed == RUN) speed *= 2;
    else if (next.speed == SLOW) speed /= 2;
    if (speed >= 8 && bas->run.ahead != -1) movement.id = bas->run.like(bas->walk, movement.id);
    else if (next.speed == SLOW && bas->crawl.ahead != -1) movement.id = bas->crawl.like(bas->walk, movement.id);

    if (bas->acceleration != -1) {
        const int most = speed * 128;
        const int distance = std::max(std::abs(left), std::abs(up)) * 128, square = speed_ * speed_;
        const bool isLast = stepCount == 1;
        if (isLast && bas->acceleration * 2 * distance < square) speed_ /= 2;
        else if (isLast ? distance < square / 2 : speed_ >= most) speed_ = std::max(speed_ - bas->acceleration, 0);
        else if (speed_ < most) speed_ = std::min(speed_ + bas->acceleration, most);
        speed = std::max(speed_ >> 7, 1);
    }
    xFine += std::max(std::min(left, speed), -speed);
    yFine += std::max(std::min(up, speed), -speed);
    if (xFine != toX || yFine != toY) return;
    stepCount--;
    if (stepsBeforeAction > 0) stepsBeforeAction--;
}

// ---- Turning --------------------------------------------------------------------------------

void PathingEntity::lookAt(int x, int y) {
    const int dx = xFine - x, dy = yFine - y;
    if (dx == 0 && dy == 0) return;
    if (dx != looked_.dx || dy != looked_.dy) looked_ = {dx, dy, truncToInt(std::atan2((double)dx, (double)dy) * 325.949) & 2047};  // most stand still while they look
    targetAngle = looked_.angle;
}

void PathingEntity::turn(Client& client) {
    if (turnSpeed == 0) return;
    if (faceEntity >= 32768) {
        const int id = faceEntity - 32768;
        const Ref<Player>& player = client.players.players.at(id == client.players.selfId ? 2047 : id);
        if (player != nullptr) lookAt(player->xFine, player->yFine);
    } else if (faceEntity != -1) {
        const Ref<Npc>& npc = client.npcs.npcs.at(faceEntity);
        if (npc != nullptr) lookAt(npc->xFine, npc->yFine);
    }
    if ((faceX != 0 || faceY != 0) && (stepCount == 0 || waiting_ > 0)) {
        lookAt((faceX - client.camera.originX * 2) * 64, (faceY - client.camera.originY * 2) * 64);
        faceX = faceY = 0;
    }

    const int off = (targetAngle - currentAngle) & 2047;
    if (off == 0) {
        turningTime_ = 0;
        yawVelocity_ = 0;
        return;
    }
    const Ref<BasType> bas = getBasType(client);
    const bool isStanding = movement.id == bas->idle;
    const int turnLeft = bas->turnLeft == -1 ? bas->walk.ahead : bas->turnLeft, turnRight = bas->turnRight == -1 ? bas->walk.ahead : bas->turnRight;
    if (bas->yaw.acceleration != 0) {
        if (isStanding && turningTime_ > 25) movement.id = turnRight;
        turnSmoothly(*bas);
        return;
    }
    turningTime_++;
    const bool isLeft = off > 1024, isDone = off < turnSpeed || off > 2048 - turnSpeed;
    if (isDone) currentAngle = targetAngle;
    else currentAngle += isLeft ? -turnSpeed : turnSpeed;
    if (isStanding && (turningTime_ > 25 || !isDone)) movement.id = isLeft ? turnLeft : turnRight;
    currentAngle &= 2047;
}

void PathingEntity::turnSmoothly(const BasType& bas) {
    const int acceleration = bas.yaw.acceleration, maxSpeed = bas.yaw.maxSpeed;
    const auto speedUpFor = [&](int distance) {
        const int slowing = std::min(divide(maxSpeed * maxSpeed, acceleration * 2), 32767);
        yawSpeedsUp_ = true;
        yawMiddle_ = distance / 2;
        if (slowing < yawMiddle_) yawMiddle_ = distance - slowing;
    };
    const int newTarget = targetAngle << 5;
    if (newTarget != yawTarget_) {
        yawTarget_ = newTarget;
        yawTurned_ = 0;
        // Goes on speeding up if it already turns the right way, and still has time to slow down
        const int right = (newTarget - yaw_) & 0xFFFF, distance = yawVelocity_ > 0 ? right : 65536 - right;
        const int slowing = divide(yawVelocity_ * yawVelocity_, acceleration * 2);
        if (yawVelocity_ != 0 && distance >= slowing && distance - slowing < 32768) speedUpFor(distance);
        else yawSpeedsUp_ = false;
    }
    if (yawVelocity_ == 0) {
        const int right = (yawTarget_ - yaw_) & 0xFFFF;
        if (right < acceleration) {
            yaw_ = yawTarget_;
        } else {
            yawTurned_ = 0;
            speedUpFor(right >= 32768 ? 65536 - right : right);
            yawVelocity_ = right >= 32768 ? -acceleration : acceleration;
        }
    } else {
        const int sign = yawVelocity_ > 0 ? 1 : -1;
        int speed = yawVelocity_ * sign;
        if (yawTurned_ >= yawMiddle_) yawSpeedsUp_ = false;
        if (!yawSpeedsUp_) speed = std::max(speed - acceleration, 0);
        else if (speed < maxSpeed) speed += acceleration;
        yawVelocity_ = speed * sign;
    }
    yaw_ = (yaw_ + yawVelocity_) & 0xFFFF;
    yawTurned_ += std::abs(yawVelocity_);
    currentAngle = yaw_ >> 5;
}

void PathingEntity::Swing::update(int newTarget, int acceleration, int maxSpeed) {
    const auto slowingFrom = [acceleration](int speed) { return divide(speed * speed, acceleration * 2); };
    if (target != newTarget) {
        target = newTarget;
        isSpeedingUp = false;
        // The original means to do this for the other way too, but compares the distance with the wrong sign.
        if (velocity > 0 && angle < target) {
            const int slowing = slowingFrom(velocity);
            isSpeedingUp = slowing <= target - angle;
            if (isSpeedingUp) middle = std::max((target + angle - slowing) / 2, target - slowingFrom(maxSpeed));
        }
    }
    if (velocity == 0) {
        const int left = target - angle;
        if (left > -acceleration && left < acceleration) {
            angle = target;
        } else {
            isSpeedingUp = true;
            middle = (target + angle) / 2;
            const int slowing = slowingFrom(maxSpeed);
            middle = left >= 0 ? std::max(middle, target - slowing) : std::min(middle, target + slowing);
            velocity = left >= 0 ? acceleration : -acceleration;
        }
    } else {
        const int sign = velocity > 0 ? 1 : -1;
        int speed = velocity * sign;
        if ((angle - middle) * sign >= 0) isSpeedingUp = false;
        if (!isSpeedingUp) speed = std::max(speed - acceleration, 0);
        else if (speed < maxSpeed) speed += acceleration;
        velocity = speed * sign;
    }
    angle += velocity;
}

// ---- Animations -----------------------------------------------------------------------------

void PathingEntity::animate(Client& client) {
    stretches = false;
    animateMovement(client);
    animateSpot(client);
    if (action.id != -1 && action.delay <= 1 && stepsBeforeAction > 0 && client.cycle >= forced.start && client.cycle > forced.end && client.seqTypes.get(action.id)->looptype == 1) {
        action.delay = 1;  // it waits until the steps before it are done
        return;
    }
    if (action.id != -1 && action.delay == 0) {
        const Ref<SeqType> seq = client.seqTypes.get(action.id);
        if (seq == nullptr || seq->frames.empty()) {
            action.id = -1;
        } else {
            action.advance(*seq, [&](int frame) { playSound(client, seq, frame); });
            stretches = seq->stretches;
        }
    }
    if (action.delay > 0) action.delay--;
    for (Animation& part : parts) {
        if (part.id == -1) continue;
        if (part.delay > 0) {
            part.delay--;
            continue;
        }
        const Ref<SeqType> seq = client.seqTypes.get(part.id);
        if (seq == nullptr || seq->frames.empty()) part.id = -1;
        else part.advance(*seq, [&](int frame) { playSound(client, seq, frame); });
    }
}

void PathingEntity::animateMovement(Client& client) {
    if (movement.id == -1) return;
    const Ref<SeqType> seq = client.seqTypes.get(movement.id);
    if (seq == nullptr || seq->frames.empty()) {
        movement.id = -1;
        return;
    }
    const int count = seq->frames.length();
    movement.time++;
    if (movement.frame < count && movement.time > seq->frameDelay.at(movement.frame)) {
        movement.time = 1;
        movement.frame++;
        playSound(client, seq, movement.frame);
    }
    if (movement.frame >= count) {
        movement.frame = 0;
        movement.time = 0;
        playSound(client, seq, 0);
    }
    movement.nextFrame = movement.frame + 1 < count ? movement.frame + 1 : 0;
}

void PathingEntity::animateSpot(Client& client) {
    if (spot.id == -1 || client.cycle < spot.start) return;
    const int id = client.spotAnimTypes.get(spot.id)->seqId;
    const Ref<SeqType> seq = id == -1 ? Ref<SeqType>() : client.seqTypes.get(id);
    if (seq == nullptr || seq->frames.empty()) {
        spot.id = -1;
        return;
    }
    const int count = seq->frames.length();
    if (spot.frame < 0) {
        spot.frame = 0;
        playSound(client, seq, 0);
    }
    spot.time++;
    if (spot.frame < count && spot.time > seq->frameDelay.at(spot.frame)) {
        spot.time = 1;
        spot.frame++;
        playSound(client, seq, spot.frame);
    }
    if (spot.frame >= count) spot.id = -1;
    spot.nextFrame = spot.frame + 1 < count ? spot.frame + 1 : -1;
}

// ---- Drawing --------------------------------------------------------------------------------

BodyPose PathingEntity::getPose(Client& client, bool isSimple) const {
    BodyPose pose;
    if (action.delay == 0) pose.action = action.now(client);
    const bool standsStill = movement.id == getBasType(client)->idle && pose.action.seq != nullptr;
    if (!isSimple && !standsStill) pose.movement = movement.now(client);
    pose.parts = parts;
    return pose;
}

void PathingEntity::lean(Client& client, Model& model) {
    const Ref<BasType> bas = getBasType(client);
    if (bas->roll.angle == 0 && bas->pitch.angle == 0) return;
    const bool leans = yawSpeedsUp_ && yawVelocity_ != 0;
    const auto turn = [&model](int angle, void (Model::*rotate)(int)) {
        if (angle == 0) return;
        const int middle = model.getMinY() / 2;
        model.translate(0, -middle, 0);
        (model.*rotate)((angle >> 5) & 2047);
        model.translate(0, middle, 0);
    };
    roll_.update(!leans ? 0 : yawVelocity_ > 0 ? bas->roll.angle : -bas->roll.angle, bas->roll.acceleration, bas->roll.maxSpeed);
    turn(roll_.angle, &Model::rotateZ);
    pitch_.update(leans ? bas->pitch.angle : 0, bas->pitch.acceleration, bas->pitch.maxSpeed);
    turn(pitch_.angle, &Model::rotateX);
}

bool PathingEntity::isFarAway(bool mayBe, int x, int height, int y, float size) {
    // Where 128 is a tile. A player is about 65 pixels tall there. The gap keeps one from changing back and forth.
    const float FAR_FROM = 1600, NOT_FAR_BELOW = 1450;
    if (!ConsoleProfile::isOn()) return false;
    const float distance = std::sqrt((float)x * x + (float)height * height + (float)y * y);
    wasFar_ = mayBe && distance > (wasFar_ ? NOT_FAR_BELOW : FAR_FROM) * size;
    return wasFar_;
}

void PathingEntity::takeTurns(Client& client, BodyPose& pose, int x, int height, int y, float size) {
    if (!client.rasteriser.takesModels() || !client.partPoser.isAllowed) return;
    const int picture = client.gameView.frame, others = client.partPoser.turns.count(picture);
    const float from = size * (others > PoseTurns::MANY ? PoseTurns::NEARER : PoseTurns::FAR);
    if (others <= PoseTurns::SOME || (float)x * x + (float)height * height + (float)y * y < from * from) {
        kept_.reset();
        return;
    }
    if (!kept_) {
        kept_.reset(new KeptPose());
        kept_->turn = client.partPoser.turns.next();
    }
    pose.kept = kept_.get();
    pose.showsKept = ((picture ^ kept_->turn) & 1) != 0 && kept_->picture == picture - 1;
    if (!pose.showsKept) kept_->picture = picture;
}

PathingEntity::Slope PathingEntity::slopeAt(Client& client, int yaw) const {
    Slope slope;
    const Ref<BasType> bas = getBasType(client);
    const int width = bas->groundWidth, length = bas->groundLength;
    if (width == 0 || length == 0) return slope;
    const int sin = MathUtils::sin.at(yaw), cos = MathUtils::cos.at(yaw);
    const auto heightAt = [&](int x, int y) {
        return client.scene.getTileHeight(client.user.plane, xFine + ((x * cos + y * sin) >> 16), yFine + ((y * cos - x * sin) >> 16));
    };
    const int w = width / 2, l = length / 2;
    const int corners[] = {heightAt(-w, -l), heightAt(w, -l), heightAt(-w, l), heightAt(w, l)};
    const auto angle = [](int from, int to, int distance) { return truncToInt(std::atan2((double)(from - to), (double)distance) * 325.95) & 2047; };
    slope.pitch = angle(std::min(corners[0], corners[1]), std::min(corners[2], corners[3]), length);
    slope.roll = angle(std::min(corners[0], corners[2]), std::min(corners[1], corners[3]), width);
    slope.height = (std::min(corners[0] + corners[3], corners[1] + corners[2]) >> 1) - tileHeight;
    return slope;
}

void PathingEntity::Slope::apply(Model& model) const {
    if (pitch != 0) model.rotateX(pitch);
    if (roll != 0) model.rotateZ(roll);
    if (height != 0) model.translate(0, height, 0);
}

Ref<Model> PathingEntity::getSpotModel(Client& client, const Slope& slope) const {
    if (spot.id == -1 || spot.frame == -1) return nullptr;
    const Ref<SpotAnimType> type = client.spotAnimTypes.get(spot.id);
    const Ref<Model> model = type->getModel(client, spot.nextFrame, spot.frame, spot.time);
    if (model == nullptr) return nullptr;
    model->translate(0, -spot.height, 0);
    if (type->alignToTerrain) slope.apply(*model);
    return model;
}

// On the ground, under everything else
void PathingEntity::drawFlat(Client& client, Model& model, int pitchSin, int pitchCos, int yawSin, int yawCos, int x, int height, int y, int level) {
    if (!client.gl.enabled) {
        // Not in the original: with depths a floor that is a model, such as paving stones, would hide what lies on it.
        float& bias = client.rasteriser.depthBias;
        const float before = bias;
        if (client.rasteriser.usesDepth) bias += 75;
        model.render(client, 0, pitchSin, pitchCos, yawSin, yawCos, x, height, y, -1, level);
        bias = before;
        return;
    }
    const float distance = client.gl.getDepthBiasDistance(), bias = client.gl.getDepthBias();
    client.gl.disableDepthMask();
    client.gl.setDepthBias(distance, bias - 150.0f);
    model.render(client, 0, pitchSin, pitchCos, yawSin, yawCos, x, height, y, -1, level);
    client.gl.enableDepthMask();
    client.gl.setDepthBias(distance, bias);
}

} // namespace rt4
