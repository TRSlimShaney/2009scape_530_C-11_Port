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
#include "ui/DisplayMode.h"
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

    void at(Client& client, float t, float result[3]) const {
        const Camera::PathPoint* const points = &client.camera.paths[path][from * 2];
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
int heightOf(Client& client, const Camera::Goal& goal) { return client.scene.getTileHeight(client.user.plane, middleOf(goal.x), middleOf(goal.y)) - goal.height; }

void approach(int& value, int to, const Camera::Goal& goal) {
    if (value < to) value = std::min(value + goal.step + (to - value) * goal.speed / 1000, to);
    else if (value > to) value = std::max(value - goal.step - (value - to) * goal.speed / 1000, to);
}

void jumpToPlace(Client& client) { client.camera.view.x = middleOf(client.camera.place.x), client.camera.view.y = middleOf(client.camera.place.y), client.camera.view.height = heightOf(client, client.camera.place); }

// How it has to look, to see the target
void findAngles(Client& client, int& pitch, int& yaw) {
    const Camera::View& view = client.camera.view;
    const int dx = middleOf(client.camera.target.x) - view.x, dy = middleOf(client.camera.target.y) - view.y, down = heightOf(client, client.camera.target) - view.height;
    const int distance = truncToInt(std::sqrt((double)(Wrapping(dx) * dx + Wrapping(dy) * dy)));
    pitch = std::min(std::max(truncToInt(std::atan2((double)down, (double)distance) * TO_ANGLE) & 2047, MIN_PITCH), MAX_PITCH);
    yaw = truncToInt(std::atan2((double)dx, (double)dy) * -TO_ANGLE) & 2047;
}

int shortestTurn(int from, int to) {
    const int turn = to - from;
    return turn > 1024 ? turn - 2048 : turn < -1024 ? turn + 2048 : turn;
}

void updateLocked(Client& client) {
    Camera::View& view = client.camera.view;
    if (client.camera.place.speed >= 100) {
        jumpToPlace(client);
    } else {
        approach(view.x, middleOf(client.camera.place.x), client.camera.place);
        approach(view.y, middleOf(client.camera.place.y), client.camera.place);
        approach(view.height, heightOf(client, client.camera.place), client.camera.place);
    }
    int pitch, yaw;
    findAngles(client, pitch, yaw);
    approach(view.pitch, pitch, client.camera.target);
    const int turn = shortestTurn(view.yaw, yaw), size = std::abs(turn) * client.camera.target.speed / 1000 + client.camera.target.step;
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

void updatePath(Client& client, Hidden& my) {
    if (my.placeCurve.path == -1 || my.targetCurve.path == -1) return;
    my.progress += (my.progress * (my.endSpeed - my.startSpeed) >> 16) + my.startSpeed;
    const bool isEnd = my.progress >= 65535;
    if (isEnd) my.progress = 65535;
    client.camera.pathJustEnded = isEnd && !my.hasEnded;
    my.hasEnded = isEnd;
    const float t = (float)my.progress / 65535.0f;
    float place[3], target[3];
    my.placeCurve.at(client, t, place);
    my.targetCurve.at(client, t, target);
    Camera::View& view = client.camera.view;
    view.x = truncToInt(place[0]) - client.camera.originX * 128;
    view.y = truncToInt(place[2]) - client.camera.originY * 128;
    view.height = -truncToInt(place[1]);
    const float dx = target[0] - place[0], dy = target[2] - place[2], down = (target[1] - place[1]) * -1.0f;
    my.pitchRadians = (float)std::atan2((double)down, std::sqrt((double)(dy * dy + dx * dx)));
    my.yawRadians = -(float)std::atan2((double)dx, (double)dy);
    view.pitch = truncToInt((double)my.pitchRadians * TO_ANGLE) & 2047;
    view.yaw = truncToInt((double)my.yawRadians * TO_ANGLE) & 2047;
}

int groundAtPlayer(Client& client) {
    if (client.players.self == nullptr || client.scene.tileHeights().empty()) return 0;
    return client.scene.getTileHeight(client.user.plane, client.padSky.x(), client.padSky.y());
}

Camera::Exact exactView(Client& client, Hidden& my) {
    const Camera::View& view = client.camera.view;
    Camera::Exact exact = {(double)view.x, (double)view.y, (double)view.height, (double)view.pitch, (double)view.yaw};
    if (client.camera.mode == Camera::PATH) {
        exact.pitch = my.pitchRadians * TO_ANGLE;
        exact.yaw = my.yawRadians * TO_ANGLE;
    }
    return exact;
}

double distanceBehind(Client& client, double pitch, int viewportHeight) {
    const double distance = 600 + pitch * 3;
    if (!client.displayMode.hasHdView()) return distance;
    // Farther away in a large window
    const int part = std::min(std::max(viewportHeight - 334, 0), 100), least = client.gameView.limits.minDistance, most = client.gameView.limits.maxDistance;
    return (part * (most - least) / 100 + least) * distance / 256;
}

void updateFollowing(Client& client, Hidden& my) {
    // The player's place, unless a controller's cursor is elsewhere
    const int x = client.padSky.x() + my.wanderX.value, y = client.padSky.y() + my.wanderY.value;
    if (std::abs(client.camera.followedX - x) > 500 || std::abs(client.camera.followedY - y) > 500) {
        client.camera.followedX = x;
        client.camera.followedY = y;
    }
    client.camera.followedX += (x - client.camera.followedX) / 16;
    client.camera.followedY += (y - client.camera.followedY) / 16;
    if (!client.preferences.keyboardCameraEnabled) return;
    for (const InterfaceInput::Key& key : client.interfaceInput.typed) {
        switch (key.code) {
            case Keyboard::KEY_UP: client.camera.pitch += 47; break;
            case Keyboard::KEY_DOWN: client.camera.pitch -= 17; break;
            case Keyboard::KEY_LEFT: client.camera.yaw -= 65; break;
            case Keyboard::KEY_RIGHT: client.camera.yaw += 191; break;
            default: break;
        }
    }
    client.camera.limitAngles();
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

Camera::Camera(Client& client) : client_(client), hidden(new Hidden()) {}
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
    const int ground = client_.scene.getTileHeight(client_.user.plane, followedX, followedY);
    int highest = 0;
    if (tileX > 3 && tileY > 3 && tileX < 100 && tileY < 100) {
        for (int x = tileX - 4; x <= tileX + 4; x++) {
            for (int y = tileY - 4; y <= tileY + 4; y++) {
                const bool isBridge = client_.user.plane < 3 && (client_.scene.renderFlags.at(1, x, y) & 2) != 0;
                highest = std::max(highest, ground - client_.scene.tileHeights().at(client_.user.plane + (isBridge ? 1 : 0), x, y));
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
        jumpToPlace(client_);
        my.before.isKnown = false;
    }
    mode = LOCKED;
}

void Camera::lookAt(const Goal& newTarget) {
    Hidden& my = *hidden;
    target = newTarget;
    if (target.speed >= 100) {
        findAngles(client_, view.pitch, view.yaw);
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
    my.before = {true, mode, followedX + originX * 128, followedY + originY * 128, groundAtPlayer(client_), my.minPitch, exactView(client_, my)};
    my.before.view.x += originX * 128;
    my.before.view.y += originY * 128;
}

void Camera::placeSmoothly(int viewportHeight) {
    Hidden& my = *hidden;
    more = {0, 0, 0, 0, 0};
    placeBehindPlayer(viewportHeight);
    if (!client_.smoothMotion.isOn()) return;
    Exact exact = exactView(client_, my);
    const bool isKnown = my.before.isKnown && my.before.mode == mode;
    if (mode == FOLLOW) {
        double x = followedX, y = followedY, ground = groundAtPlayer(client_), least = my.minPitch;
        const int fromX = my.before.followedX - originX * 128, fromY = my.before.followedY - originY * 128;
        if (isKnown && std::abs(followedX - fromX) < 100 && std::abs(followedY - fromY) < 100) {
            x = client_.smoothMotion.between(fromX, x);
            y = client_.smoothMotion.between(fromY, y);
            least = client_.smoothMotion.between(my.before.minPitch, least);
            if (std::abs(ground - my.before.ground) < 100) ground = client_.smoothMotion.between(my.before.ground, ground);
        }
        exact.yaw = my.wanderYaw.value + yaw;
        exact.pitch = std::max(pitch, least / 256);
        if (shakes.at(PITCH).isOn) exact.pitch = std::max(exact.pitch, shakes.at(PITCH).amplitude + 128.0);
        const double distance = distanceBehind(client_, exact.pitch, viewportHeight), up = exact.pitch / TO_ANGLE, turn = exact.yaw / TO_ANGLE;
        exact.x = x + std::sin(turn) * std::cos(up) * distance;
        exact.y = y - std::cos(turn) * std::cos(up) * distance;
        exact.height = ground - 50 - std::sin(up) * distance;
    } else if (isKnown) {
        const double fromX = my.before.view.x - originX * 128, fromY = my.before.view.y - originY * 128;
        if (std::abs(exact.x - fromX) > 512 || std::abs(exact.y - fromY) > 512) return;
        exact.x = client_.smoothMotion.between(fromX, exact.x);
        exact.y = client_.smoothMotion.between(fromY, exact.y);
        exact.height = client_.smoothMotion.between(my.before.view.height, exact.height);
        exact.pitch = client_.smoothMotion.turnBetween(my.before.view.pitch, exact.pitch);
        exact.yaw = client_.smoothMotion.turnBetween(my.before.view.yaw, exact.yaw);
    }
    const auto split = [this](double value, int& whole, double& rest) {
        whole = (int)std::floor(value + 0.5);
        rest = client_.gl.enabled ? value - whole : 0.0;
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
    client_.miniMap.reset();  // here, as it takes its random numbers between those of the camera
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
    if (mode == FOLLOW) updateFollowing(client_, my);
    else if (mode == LOCKED) updateLocked(client_);
    else updatePath(client_, my);
    for (Shake& shake : shakes) shake.time++;
    wander(my);
}

void Camera::updateForLogin() {
    Hidden& my = *hidden;
    if (mode == LOCKED) updateLocked(client_);
    else updatePath(client_, my);
}

void Camera::placeBehindPlayer(int viewportHeight) {
    Hidden& my = *hidden;
    if (mode != FOLLOW) return;
    view.yaw = (my.wanderYaw.value + truncToInt(yaw)) & 2047;
    view.pitch = std::max(truncToInt(pitch), my.minPitch / 256);
    if (shakes.at(PITCH).isOn) view.pitch = std::max(view.pitch, shakes.at(PITCH).amplitude + 128);
    const int distance = (int)distanceBehind(client_, view.pitch, viewportHeight);
    const int up = (2048 - view.pitch) & 2047, turn = (2048 - view.yaw) & 2047;
    const int away = MathUtils::cos.at(up) * distance >> 16;
    view.x = followedX - (MathUtils::sin.at(turn) * away >> 16);
    view.y = followedY - (MathUtils::cos.at(turn) * away >> 16);
    view.height = client_.scene.getTileHeight(client_.user.plane, client_.padSky.x(), client_.padSky.y()) - 50 - (MathUtils::sin.at(up) * -distance >> 16);
}

} // namespace rt4
