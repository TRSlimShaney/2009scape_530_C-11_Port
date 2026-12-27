#include "world/Camera.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>

#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/MathUtils.h"
#include "core/Random.h"
#include "gamepad/PadSky.h"
#include "graphics/GlRenderer.h"
#include "ui/GameView.h"
#include "ui/InterfaceInput.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/SmoothMotion.h"
#include "world/User.h"

namespace rt4 {

namespace {

const int MIN_PITCH = 128, MAX_PITCH = 383;
const double TO_ANGLE = 325.949;  // 2048 / 2 pi

// So that no two players see quite the same, the view is a bit to the side, and that changes slowly.
struct Wander {
    int most;
    int step;
    int value;

    void start() { value = truncToInt(randomDouble() * (most * 2.0)) - most; }
    void move() { value += step; }
    void turnBack() {
        if (value < -most) step = std::abs(step);
        if (value > most) step = -std::abs(step);
    }
};

// The curves of PATH
struct Curve {
    int path = -1, from = 0;

    void at(float t, float result[3]) const {
        const Camera::PathPoint* const points = &theClient().camera.paths[path][from * 2];
        int Camera::PathPoint::* const axes[] = {&Camera::PathPoint::x, &Camera::PathPoint::height, &Camera::PathPoint::y};
        for (int i = 0; i < 3; i++) {
            const int start = points[0].*axes[i], end = points[2].*axes[i];
            const int control = points[1].*axes[i] * 3, endControl = (end * 2 - points[3].*axes[i]) * 3;
            const int a = end + control - start - endControl, b = endControl + start * 3 - control * 2, c = control - start * 3;
            result[i] = (float)start + (((float)a * t + (float)b) * t + (float)c) * t;
        }
    }
};

// For SmoothMotion: how it was before the last step. Places are in the world, as the map can begin somewhere
// else since.
struct Before {
    bool isKnown;
    Camera::Mode mode;
    int followedX, followedY;
    int ground, minPitch;
    Camera::Exact view;  // if it isn't for FOLLOW
};

int middleOf(int tile) { return tile * 128 + 64; }
int heightOf(const Camera::Goal& goal) { return theClient().scene.getTileHeight(theClient().user.plane, middleOf(goal.x), middleOf(goal.y)) - goal.height; }

void approach(int& value, int to, const Camera::Goal& goal) {
    if (value < to) value = std::min(value + goal.step + (to - value) * goal.speed / 1000, to);
    else if (value > to) value = std::max(value - goal.step - (value - to) * goal.speed / 1000, to);
}

void jumpToPlace() { theClient().camera.view.x = middleOf(theClient().camera.place.x), theClient().camera.view.y = middleOf(theClient().camera.place.y), theClient().camera.view.height = heightOf(theClient().camera.place); }

// How it has to look, to see the target
void findAngles(int& pitch, int& yaw) {
    const Camera::View& view = theClient().camera.view;
    const int dx = middleOf(theClient().camera.target.x) - view.x, dy = middleOf(theClient().camera.target.y) - view.y, down = heightOf(theClient().camera.target) - view.height;
    const int distance = truncToInt(std::sqrt((double)(Wrapping(dx) * dx + Wrapping(dy) * dy)));
    pitch = std::min(std::max(truncToInt(std::atan2((double)down, (double)distance) * TO_ANGLE) & 2047, MIN_PITCH), MAX_PITCH);
    yaw = truncToInt(std::atan2((double)dx, (double)dy) * -TO_ANGLE) & 2047;
}

int shortestTurn(int from, int to) {
    const int turn = to - from;
    return turn > 1024 ? turn - 2048 : turn < -1024 ? turn + 2048 : turn;
}

void updateLocked() {
    Camera::View& view = theClient().camera.view;
    if (theClient().camera.place.speed >= 100) {
        jumpToPlace();
    } else {
        approach(view.x, middleOf(theClient().camera.place.x), theClient().camera.place);
        approach(view.y, middleOf(theClient().camera.place.y), theClient().camera.place);
        approach(view.height, heightOf(theClient().camera.place), theClient().camera.place);
    }
    int pitch, yaw;
    findAngles(pitch, yaw);
    approach(view.pitch, pitch, theClient().camera.target);
    const int turn = shortestTurn(view.yaw, yaw), size = std::abs(turn) * theClient().camera.target.speed / 1000 + theClient().camera.target.step;
    if (turn != 0) view.yaw = (view.yaw + (turn > 0 ? size : -size)) & 2047;
    const int left = shortestTurn(view.yaw, yaw);
    if ((left < 0 && turn > 0) || (left > 0 && turn < 0)) view.yaw = yaw;
}

} // namespace

struct Camera::Hidden {
    int minPitch = 0;            // over hills, in 256ths
    Wander wanderX = {50, 2, 0}, wanderY = {55, 2, 0}, wanderYaw = {40, 1, 0};
    int wanderTime = 0;
    Curve placeCurve, targetCurve;
    int startSpeed = 0, endSpeed = 0;
    int progress = 0;  // of 65535
    bool hasEnded = false;
    float pitchRadians = 0, yawRadians = 0;
    Before before = {false, Camera::NONE, 0, 0, 0, 0, {0, 0, 0, 0, 0}};
};

namespace {

typedef Camera::Hidden Hidden;

void updatePath(Hidden& my) {
    if (my.placeCurve.path == -1 || my.targetCurve.path == -1) return;
    my.progress += (my.progress * (my.endSpeed - my.startSpeed) >> 16) + my.startSpeed;
    const bool isEnd = my.progress >= 65535;
    if (isEnd) my.progress = 65535;
    theClient().camera.pathJustEnded = isEnd && !my.hasEnded;
    my.hasEnded = isEnd;
    const float t = (float)my.progress / 65535.0f;
    float place[3], target[3];
    my.placeCurve.at(t, place);
    my.targetCurve.at(t, target);
    Camera::View& view = theClient().camera.view;
    view.x = truncToInt(place[0]) - theClient().camera.originX * 128;
    view.y = truncToInt(place[2]) - theClient().camera.originY * 128;
    view.height = -truncToInt(place[1]);
    const float dx = target[0] - place[0], dy = target[2] - place[2], down = (target[1] - place[1]) * -1.0f;
    my.pitchRadians = (float)std::atan2((double)down, std::sqrt((double)(dy * dy + dx * dx)));
    my.yawRadians = -(float)std::atan2((double)dx, (double)dy);
    view.pitch = truncToInt((double)my.pitchRadians * TO_ANGLE) & 2047;
    view.yaw = truncToInt((double)my.yawRadians * TO_ANGLE) & 2047;
}

int groundAtPlayer() {
    if (theClient().players.self == nullptr || theClient().scene.tileHeights().empty()) return 0;
    return theClient().scene.getTileHeight(theClient().user.plane, theClient().padSky.x(), theClient().padSky.y());
}

Camera::Exact exactView(Hidden& my) {
    const Camera::View& view = theClient().camera.view;
    Camera::Exact exact = {(double)view.x, (double)view.y, (double)view.height, (double)view.pitch, (double)view.yaw};
    if (theClient().camera.mode == Camera::PATH) {
        exact.pitch = my.pitchRadians * TO_ANGLE;
        exact.yaw = my.yawRadians * TO_ANGLE;
    }
    return exact;
}

double distanceBehind(double pitch, int viewportHeight) {
    const double distance = 600 + pitch * 3;
    if (!theClient().gl.enabled) return distance;
    // Farther away in a large window
    const int part = std::min(std::max(viewportHeight - 334, 0), 100), least = theClient().gameView.limits.minDistance, most = theClient().gameView.limits.maxDistance;
    return (part * (most - least) / 100 + least) * distance / 256;
}

void updateFollowing(Hidden& my) {
    // The player's place, unless a controller's cursor is elsewhere
    const int x = theClient().padSky.x() + my.wanderX.value, y = theClient().padSky.y() + my.wanderY.value;
    if (std::abs(theClient().camera.followedX - x) > 500 || std::abs(theClient().camera.followedY - y) > 500) {
        theClient().camera.followedX = x;
        theClient().camera.followedY = y;
    }
    theClient().camera.followedX += (x - theClient().camera.followedX) / 16;
    theClient().camera.followedY += (y - theClient().camera.followedY) / 16;
    if (!theClient().preferences.keyboardCameraEnabled) return;
    for (const InterfaceInput::Key& key : theClient().interfaceInput.typed) {
        switch (key.code) {
            case Keyboard::KEY_UP: theClient().camera.pitch += 47; break;
            case Keyboard::KEY_DOWN: theClient().camera.pitch -= 17; break;
            case Keyboard::KEY_LEFT: theClient().camera.yaw -= 65; break;
            case Keyboard::KEY_RIGHT: theClient().camera.yaw += 191; break;
            default: break;
        }
    }
    theClient().camera.limitAngles();
}

void wander(Hidden& my) {
    if (++my.wanderTime > 500) {
        my.wanderTime = 0;
        const int which = (int)(randomDouble() * 8.0);
        if ((which & 4) != 0) my.wanderYaw.move();
        if ((which & 2) != 0) my.wanderY.move();
        if ((which & 1) != 0) my.wanderX.move();
    }
    for (Wander* const one : {&my.wanderX, &my.wanderY, &my.wanderYaw}) one->turnBack();
}

} // namespace

Camera::Camera() : hidden(new Hidden()) {}
Camera::~Camera() = default;

void Camera::getDegrees(float& pitchDegrees, float& yawDegrees) {
    Hidden& my = *hidden;
    if (more.x != 0 || more.y != 0 || more.height != 0 || more.pitch != 0 || more.yaw != 0) {
        pitchDegrees = (float)((view.pitch + more.pitch) * 0.17578125);
        yawDegrees = (float)((view.yaw + more.yaw) * 0.17578125);
        return;
    }
    const bool isPath = mode == PATH;
    pitchDegrees = isPath ? my.pitchRadians * 360.0f / 6.2831855f : (float)view.pitch * 0.17578125f;
    yawDegrees = isPath ? my.yawRadians * 360.0f / 6.2831855f : (float)view.yaw * 0.17578125f;
}

void Camera::setAngles(int newPitch, int newYaw) {
    pitch = newPitch;
    yaw = newYaw;
    if (mode == LOCKED) {
        view.pitch = newPitch;
        view.yaw = newYaw;
    }
    limitAngles();
}

void Camera::limitAngles() {
    Hidden& my = *hidden;
    pitch = std::min(std::max(pitch, (double)MIN_PITCH), (double)MAX_PITCH);
    yaw = std::fmod(std::fmod(yaw, 2047.0) + 2047.0, 2047.0);  // not 2048, as in the original
    const int tileX = followedX >> 7, tileY = followedY >> 7;
    const int ground = theClient().scene.getTileHeight(theClient().user.plane, followedX, followedY);
    int highest = 0;
    if (tileX > 3 && tileY > 3 && tileX < 100 && tileY < 100) {
        for (int x = tileX - 4; x <= tileX + 4; x++) {
            for (int y = tileY - 4; y <= tileY + 4; y++) {
                const bool isBridge = theClient().user.plane < 3 && (theClient().scene.renderFlags.at(1, x, y) & 2) != 0;
                highest = std::max(highest, ground - theClient().scene.tileHeights().at(theClient().user.plane + (isBridge ? 1 : 0), x, y));
            }
        }
    }
    const int goal = std::min(std::max(highest * 192, 32768), 98048);
    my.minPitch += (goal - my.minPitch) / (goal > my.minPitch ? 24 : 80);
}

void Camera::goTo(const Goal& newPlace, bool jumps) {
    Hidden& my = *hidden;
    place = newPlace;
    if (jumps && place.speed >= 100) {
        jumpToPlace();
        my.before.isKnown = false;
    }
    mode = LOCKED;
}

void Camera::lookAt(const Goal& newTarget) {
    Hidden& my = *hidden;
    target = newTarget;
    if (target.speed >= 100) {
        findAngles(view.pitch, view.yaw);
        my.before.isKnown = false;
    }
    mode = LOCKED;
}

bool Camera::followPath(int path, int from, int targetPath, int targetFrom, int startSpeed, int endSpeed) {
    Hidden& my = *hidden;
    const auto exists = [this](int which, int point) { return which >= 0 && which < 2 && point >= 0 && (int)paths[which].size() / 2 > point + 1; };
    if (!exists(path, from) || !exists(targetPath, targetFrom)) return false;
    my.placeCurve.path = path;
    my.placeCurve.from = from;
    my.targetCurve.path = targetPath;
    my.targetCurve.from = targetFrom;
    my.startSpeed = startSpeed;
    my.endSpeed = endSpeed;
    my.progress = 0;
    mode = PATH;
    return true;
}

void Camera::shake() {
    for (int i = 0; i < shakes.length(); i++) {
        const Shake& shake = shakes.at(i);
        if (!shake.isOn) continue;
        const int by = truncToInt((double)-shake.random + (double)(shake.random * 2 + 1) * randomDouble() + std::sin((double)shake.time * ((double)shake.frequency / 100.0)) * (double)shake.amplitude);
        switch (i) {
            case X: view.x += by; break;
            case HEIGHT: view.height += by; break;
            case Y: view.y += by; break;
            case YAW: view.yaw = (view.yaw + by) & 2047; break;
            case PITCH: view.pitch = std::min(std::max(view.pitch + by, MIN_PITCH), MAX_PITCH); break;
            default: break;
        }
    }
}

void Camera::beforeStep() {
    Hidden& my = *hidden;
    my.before = {true, mode, followedX + originX * 128, followedY + originY * 128, groundAtPlayer(), my.minPitch, exactView(my)};
    my.before.view.x += originX * 128;
    my.before.view.y += originY * 128;
}

void Camera::placeSmoothly(int viewportHeight) {
    Hidden& my = *hidden;
    more = {0, 0, 0, 0, 0};
    placeBehindPlayer(viewportHeight);
    if (!theClient().smoothMotion.isOn()) return;
    Exact exact = exactView(my);
    const bool isKnown = my.before.isKnown && my.before.mode == mode;
    if (mode == FOLLOW) {
        double x = followedX, y = followedY, ground = groundAtPlayer(), least = my.minPitch;
        const int fromX = my.before.followedX - originX * 128, fromY = my.before.followedY - originY * 128;
        if (isKnown && std::abs(followedX - fromX) < 100 && std::abs(followedY - fromY) < 100) {
            x = theClient().smoothMotion.between(fromX, x);
            y = theClient().smoothMotion.between(fromY, y);
            least = theClient().smoothMotion.between(my.before.minPitch, least);
            if (std::abs(ground - my.before.ground) < 100) ground = theClient().smoothMotion.between(my.before.ground, ground);
        }
        exact.yaw = my.wanderYaw.value + yaw;
        exact.pitch = std::max(pitch, least / 256);
        if (shakes.at(PITCH).isOn) exact.pitch = std::max(exact.pitch, shakes.at(PITCH).amplitude + 128.0);
        const double distance = distanceBehind(exact.pitch, viewportHeight), up = exact.pitch / TO_ANGLE, turn = exact.yaw / TO_ANGLE;
        exact.x = x + std::sin(turn) * std::cos(up) * distance;
        exact.y = y - std::cos(turn) * std::cos(up) * distance;
        exact.height = ground - 50 - std::sin(up) * distance;
    } else if (isKnown) {
        const double fromX = my.before.view.x - originX * 128, fromY = my.before.view.y - originY * 128;
        if (std::abs(exact.x - fromX) > 512 || std::abs(exact.y - fromY) > 512) return;
        exact.x = theClient().smoothMotion.between(fromX, exact.x);
        exact.y = theClient().smoothMotion.between(fromY, exact.y);
        exact.height = theClient().smoothMotion.between(my.before.view.height, exact.height);
        exact.pitch = theClient().smoothMotion.turnBetween(my.before.view.pitch, exact.pitch);
        exact.yaw = theClient().smoothMotion.turnBetween(my.before.view.yaw, exact.yaw);
    }
    const auto split = [](double value, int& whole, double& rest) {
        whole = (int)std::floor(value + 0.5);
        rest = theClient().gl.enabled ? value - whole : 0.0;
    };
    split(exact.x, view.x, more.x);
    split(exact.y, view.y, more.y);
    split(exact.height, view.height, more.height);
    split(exact.pitch, view.pitch, more.pitch);
    split(exact.yaw, view.yaw, more.yaw);
    view.pitch &= 2047;
    view.yaw &= 2047;
}

void Camera::reset() {
    Hidden& my = *hidden;
    my.wanderX.start();
    yaw = (truncToInt(randomDouble() * 20.0) - 10) & 2047;
    my.wanderY.start();
    theClient().miniMap.reset();  // here, as it takes its random numbers between those of the camera
    my.wanderYaw.start();
    place = target = Goal();
}

void Camera::release() {
    Hidden& my = *hidden;
    for (Shake& shake : shakes) shake.isOn = false;
    target.step = target.speed = 0;
    my.placeCurve.path = my.targetCurve.path = -1;
    mode = FOLLOW;
}

void Camera::shift(int x, int y) {
    view.x += x * 128;
    view.y += y * 128;
    for (Goal* const goal : {&place, &target}) {
        goal->x += x;
        goal->y += y;
    }
}

void Camera::update() {
    Hidden& my = *hidden;
    if (mode == FOLLOW) updateFollowing(my);
    else if (mode == LOCKED) updateLocked();
    else updatePath(my);
    for (Shake& shake : shakes) shake.time++;
    wander(my);
}

void Camera::updateForLogin() {
    Hidden& my = *hidden;
    if (mode == LOCKED) updateLocked();
    else updatePath(my);
}

void Camera::placeBehindPlayer(int viewportHeight) {
    Hidden& my = *hidden;
    if (mode != FOLLOW) return;
    view.yaw = (my.wanderYaw.value + truncToInt(yaw)) & 2047;
    view.pitch = std::max(truncToInt(pitch), my.minPitch / 256);
    if (shakes.at(PITCH).isOn) view.pitch = std::max(view.pitch, shakes.at(PITCH).amplitude + 128);
    const int distance = (int)distanceBehind(view.pitch, viewportHeight);
    const int up = (2048 - view.pitch) & 2047, turn = (2048 - view.yaw) & 2047;
    const int away = MathUtils::cos.at(up) * distance >> 16;
    view.x = followedX - (MathUtils::sin.at(turn) * away >> 16);
    view.y = followedY - (MathUtils::cos.at(turn) * away >> 16);
    view.height = theClient().scene.getTileHeight(theClient().user.plane, theClient().padSky.x(), theClient().padSky.y()) - 50 - (MathUtils::sin.at(up) * -distance >> 16);
}

} // namespace rt4
