#include "rt4/Camera.h"

#include <cmath>

#include "rt4/GlRenderer.h"
#include "rt4/InterfaceList.h"
#include "rt4/Keyboard.h"
#include "rt4/MathUtils.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PadSky.h"
#include "rt4/PlayerList.h"
#include "rt4/Preferences.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<jvm::JArray<int> > > Camera::cameraPathData;
jvm::JArray<int> Camera::cameraJitter;
jvm::JArray<int> Camera::cameraAmplitude;
jvm::JArray<int> Camera::cameraFrequency;
jvm::JArray<bool> Camera::customCameraActive;
double Camera::pitchTarget = 128.0;
double Camera::yawTarget = 0.0;
double Camera::pitchAccel = 0.0;
int Camera::cameraY;
int Camera::cameraX;
int Camera::cameraPitch;
int Camera::cameraYaw;
int Camera::cameraType;
int Camera::lookAtSplineIndex = 0;
int Camera::lookAtPathId = -1;
int Camera::moveSplineSpeedEnd = 0;
int Camera::moveSplineSpeedStart = 0;
int Camera::splineProgress = 0;
int Camera::moveSplineIndex = 0;
int Camera::movePathId = -1;
int Camera::originY;
int Camera::originX;
bool Camera::splineJustFinished = false;
int Camera::renderX;
int Camera::renderY;
int Camera::lockedTargetY;
int Camera::lockedLookAtX;
int Camera::lockedLookAtY;
int Camera::lockedTargetX;
bool Camera::splineFinished = false;
float Camera::yawRadians;
int Camera::ZOOM = 600;
int Camera::lockedMoveSpeed;
int Camera::lockedLookAtHeight;
int Camera::lockedMinStep;
int Camera::cameraOffsetX = 0;
int Camera::offsetXDelta = 2;
int Camera::maxPitchDistance = 0;
int Camera::cameraOffsetY = 0;
int Camera::yawDrift = 0;
int Camera::renderZ;
float Camera::pitchRadians;
int Camera::lockedTargetHeight;
int Camera::lockedAngleSpeed;
int Camera::lockedMinMoveStep;

Camera::Camera() {
}

Camera::~Camera() {
}

double Camera::mod(double a, double b) {
    return std::fmod(((std::fmod(a, b)) + b), b);
}

void Camera::clampCameraAngle() {
    if (pitchTarget < 128) {
        pitchTarget = (double)128;
    }
    if (pitchTarget > 383) {
        pitchTarget = (double)383;
    }
    yawTarget = mod(yawTarget, 2047.0);
    int tileX = cameraX >> 7;
    int tileY = cameraY >> 7;
    int groundHeight = SceneGraph::getTileHeight(Player::plane, cameraX, cameraY);
    int maxHeight = 0;
    int i = 0;
    if (tileX > 3 && tileY > 3 && tileX < 100 && tileY < 100) {
        for (i = tileX - 4; i <= tileX + 4; i++) {
            for (int j = tileY - 4; j <= tileY + 4; j++) {
                int plane = Player::plane;
                if (plane < 3 && (SceneGraph::renderFlags[1][i][j] & 0x2) == 2) {
                    plane++;
                }
                int heightDiff = (SceneGraph::occlusionHeights[plane][i][j] & 0xFF) * 8 + groundHeight - SceneGraph::tileHeights[plane][i][j];
                if (heightDiff > maxHeight) {
                    maxHeight = heightDiff;
                }
            }
        }
    }
    i = maxHeight * 192;
    if (i > 98048) {
        i = 98048;
    }
    if (i < 32768) {
        i = 32768;
    }
    if (maxPitchDistance < i) {
        maxPitchDistance += (i - maxPitchDistance) / 24;
    } else if (i < maxPitchDistance) {
        maxPitchDistance += (i - maxPitchDistance) / 80;
    }
}

void Camera::updateLockedCamera() {
    int targetFineY = lockedTargetY * 128 + 64;
    int targetFineX = lockedTargetX * 128 + 64;
    int targetZ = SceneGraph::getTileHeight(Player::plane, targetFineX, targetFineY) - lockedTargetHeight;
    if (lockedMoveSpeed >= 100) {
        renderX = lockedTargetX * 128 + 64;
        renderY = lockedTargetY * 128 + 64;
        renderZ = SceneGraph::getTileHeight(Player::plane, renderX, renderY) - lockedTargetHeight;
    } else {
        if (renderX < targetFineX) {
            renderX += lockedMinMoveStep + lockedMoveSpeed * (targetFineX - renderX) / 1000;
            if (renderX > targetFineX) {
                renderX = targetFineX;
            }
        }
        if (renderZ < targetZ) {
            renderZ += (targetZ - renderZ) * lockedMoveSpeed / 1000 + lockedMinMoveStep;
            if (renderZ > targetZ) {
                renderZ = targetZ;
            }
        }
        if (renderX > targetFineX) {
            renderX -= lockedMinMoveStep + (renderX - targetFineX) * lockedMoveSpeed / 1000;
            if (renderX < targetFineX) {
                renderX = targetFineX;
            }
        }
        if (renderY < targetFineY) {
            renderY += lockedMinMoveStep + lockedMoveSpeed * (targetFineY - renderY) / 1000;
            if (targetFineY < renderY) {
                renderY = targetFineY;
            }
        }
        if (targetZ < renderZ) {
            renderZ -= (renderZ - targetZ) * lockedMoveSpeed / 1000 + lockedMinMoveStep;
            if (targetZ > renderZ) {
                renderZ = targetZ;
            }
        }
        if (renderY > targetFineY) {
            renderY -= lockedMinMoveStep + (renderY - targetFineY) * lockedMoveSpeed / 1000;
            if (targetFineY > renderY) {
                renderY = targetFineY;
            }
        }
    }
    targetFineY = lockedLookAtY * 128 + 64;
    targetFineX = lockedLookAtX * 128 + 64;
    targetZ = SceneGraph::getTileHeight(Player::plane, targetFineX, targetFineY) - lockedLookAtHeight;
    int dz = targetZ - renderZ;
    int dy = targetFineY - renderY;
    int dx = targetFineX - renderX;
    int horizontalDist = jvm::d2i(std::sqrt((double)(dx * dx + dy * dy)));
    int targetPitch = jvm::d2i((std::atan2((double)dz, (double)horizontalDist) * 325.949)) & 0x7FF;
    if (targetPitch < 128) {
        targetPitch = 128;
    }
    if (targetPitch > 383) {
        targetPitch = 383;
    }
    int targetYaw = jvm::d2i((-325.949 * std::atan2((double)dx, (double)dy))) & 0x7FF;
    if (cameraPitch < targetPitch) {
        cameraPitch += lockedMinStep + lockedAngleSpeed * (targetPitch - cameraPitch) / 1000;
        if (cameraPitch > targetPitch) {
            cameraPitch = targetPitch;
        }
    }
    if (cameraPitch > targetPitch) {
        cameraPitch -= (cameraPitch - targetPitch) * lockedAngleSpeed / 1000 + lockedMinStep;
        if (cameraPitch < targetPitch) {
            cameraPitch = targetPitch;
        }
    }
    int yawDelta = targetYaw - cameraYaw;
    if (yawDelta > 1024) {
        yawDelta -= 2048;
    }
    if (yawDelta < -1024) {
        yawDelta += 2048;
    }
    if (yawDelta > 0) {
        cameraYaw += yawDelta * lockedAngleSpeed / 1000 + lockedMinStep;
        cameraYaw &= 0x7FF;
    }
    if (yawDelta < 0) {
        cameraYaw -= lockedAngleSpeed * -yawDelta / 1000 + lockedMinStep;
        cameraYaw &= 0x7FF;
    }
    int yawCheck = targetYaw - cameraYaw;
    if (yawCheck > 1024) {
        yawCheck -= 2048;
    }
    if (yawCheck < -1024) {
        yawCheck += 2048;
    }
    if ((yawCheck < 0 && yawDelta > 0) || (yawCheck > 0 && yawDelta < 0)) {
        cameraYaw = targetYaw;
    }
}

void Camera::updateLoginScreenCamera() {
    if ((movePathId == -1) || (lookAtPathId == -1)) {
        return;
    }
    int speed = ((splineProgress * (moveSplineSpeedEnd - moveSplineSpeedStart)) >> 16) + moveSplineSpeedStart;
    jvm::JArray<float> renderCoordinates = jvm::JArray<float>(3);
    splineProgress += speed;
    if (splineProgress >= 65535) {
        splineProgress = 65535;
        splineJustFinished = !splineFinished;
        splineFinished = true;
    } else {
        splineFinished = false;
        splineJustFinished = false;
    }
    float t = (float)splineProgress / 65535.0f;
    int moveOffset = moveSplineIndex * 2;
    int c0 = 0;
    int c1 = 0;
    int c2 = 0;
    int c3 = 0;
    int c4 = 0;
    int c5 = 0;
    int c6 = 0;
    for (int axis = 0; axis < 3; axis++) {
        c2 = (cameraPathData[movePathId][moveOffset + 2][axis] + cameraPathData[movePathId][moveOffset + 2][axis] - cameraPathData[movePathId][moveOffset + 3][axis]) * 3;
        c3 = cameraPathData[movePathId][moveOffset][axis];
        c1 = cameraPathData[movePathId][moveOffset + 1][axis] * 3;
        c0 = cameraPathData[movePathId][moveOffset][axis] * 3;
        c4 = c1 - c0;
        c5 = c2 + c0 - c1 * 2;
        c6 = cameraPathData[movePathId][moveOffset + 2][axis] + c1 - c3 - c2;
        renderCoordinates[axis] = (float)c3 + (((float)c6 * t + (float)c5) * t + (float)c4) * t;
    }
    renderZ = jvm::f2i(renderCoordinates[1]) * -1;
    renderX = jvm::f2i(renderCoordinates[0]) - originX * 128;
    renderY = jvm::f2i(renderCoordinates[2]) - originY * 128;
    jvm::JArray<float> lookAtCoords = jvm::JArray<float>(3);
    c0 = lookAtSplineIndex * 2;
    for (c1 = 0; c1 < 3; c1++) {
        c2 = cameraPathData[lookAtPathId][c0][c1] * 3;
        c4 = (cameraPathData[lookAtPathId][c0 + 2][c1] + cameraPathData[lookAtPathId][c0 + 2][c1] - cameraPathData[lookAtPathId][c0 + 3][c1]) * 3;
        c5 = cameraPathData[lookAtPathId][c0][c1];
        c3 = cameraPathData[lookAtPathId][c0 + 1][c1] * 3;
        c6 = c3 - c2;
        int quadCoeff = c4 + c2 - c3 * 2;
        int cubicCoeff = cameraPathData[lookAtPathId][c0 + 2][c1] + c3 - c4 - c5;
        lookAtCoords[c1] = (float)c5 + t * (t * (t * (float)cubicCoeff + (float)quadCoeff) + (float)c6);
    }
    float dx = lookAtCoords[0] - renderCoordinates[0];
    float dz = lookAtCoords[2] - renderCoordinates[2];
    float dy = (lookAtCoords[1] - renderCoordinates[1]) * -1.0f;
    double horizontalDist = std::sqrt((double)(dz * dz + dx * dx));
    pitchRadians = (float)std::atan2((double)dy, horizontalDist);
    yawRadians = -((float)std::atan2((double)dx, (double)dz));
    cameraPitch = jvm::d2i(((double)pitchRadians * 325.949)) & 0x7FF;
    cameraYaw = jvm::d2i(((double)yawRadians * 325.949)) & 0x7FF;
}

void Camera::setLockedLookAt(int height, int tileY, int minStep, int tileX, int angleSpeed) {
    lockedMinStep = minStep;
    lockedLookAtY = tileY;
    lockedAngleSpeed = angleSpeed;
    lockedLookAtX = tileX;
    lockedLookAtHeight = height;
    if (lockedAngleSpeed >= 100) {
        int fineX = lockedLookAtX * 128 + 64;
        int fineY = lockedLookAtY * 128 + 64;
        int fineZ = SceneGraph::getTileHeight(Player::plane, fineX, fineY) - lockedLookAtHeight;
        int dz = fineZ - renderZ;
        int dx = fineX - renderX;
        int dy = fineY - renderY;
        int horizontalDist = jvm::d2i(std::sqrt((double)(dy * dy + dx * dx)));
        cameraPitch = jvm::d2i((std::atan2((double)dz, (double)horizontalDist) * 325.949)) & 0x7FF;
        cameraYaw = jvm::d2i((std::atan2((double)dx, (double)dy) * -325.949)) & 0x7FF;
        if (cameraPitch < 128) {
            cameraPitch = 128;
        }
        if (cameraPitch > 383) {
            cameraPitch = 383;
        }
    }
    cameraType = 2;
}

void Camera::setLockedPosition(bool initialize, int minMoveStep, int height, int moveSpeed, int tileY, int tileX) {
    lockedMoveSpeed = moveSpeed;
    lockedTargetHeight = height;
    lockedTargetX = tileX;
    lockedMinMoveStep = minMoveStep;
    lockedTargetY = tileY;
    if (initialize && Camera::lockedMoveSpeed >= 100) {
        renderX = lockedTargetX * 128 + 64;
        renderY = lockedTargetY * 128 + 64;
        renderZ = SceneGraph::getTileHeight(Player::plane, renderX, renderY) - lockedTargetHeight;
    }
    cameraType = 2;
}

void Camera::resetCameraEffects() {
    for (int i = 0; i < 5; i++) {
        customCameraActive[i] = false;
    }
    lockedMinStep = 0;
    lockedAngleSpeed = 0;
    movePathId = -1;
    lookAtPathId = -1;
    cameraType = 1;
}

void Camera::updatePlayerCamera() {
    // PadSky is not in Java: the player's place unless a controller's cursor is elsewhere
    int playerX = PadSky::x() + cameraOffsetX;
    int playerY = PadSky::y() + cameraOffsetY;
    if ((cameraX - playerX < -500) || (cameraX - playerX > 500) || (cameraY - playerY < -500) || (cameraY - playerY > 500)) {
        cameraX = playerX;
        cameraY = playerY;
    }
    if (cameraY != playerY) {
        cameraY += (playerY - cameraY) / 16;
    }
    if (cameraX != playerX) {
        cameraX += (playerX - cameraX) / 16;
    }
    if (Preferences::keyboardCameraEnabled) {
        for (int i = 0; i < InterfaceList::keyQueueSize; i++) {
            int code = InterfaceList::keyCodes[i];
            if (code == Keyboard::KEY_UP) {
                pitchTarget += 47;
            } else if (code == Keyboard::KEY_DOWN) {
                pitchTarget -= 17;
            } else if (code == Keyboard::KEY_LEFT) {
                yawTarget -= 65;
            } else if (code == Keyboard::KEY_RIGHT) {
                yawTarget += 191;
            }
        }
        clampCameraAngle();
    }
}

void Camera::calculateRenderPosition(int x, int pitch, int z, int distance, int yaw, int y, int camPitch) {
    int scaledPitch = 0;
    int viewDist = 0;
    if (GlRenderer::enabled) {
        scaledPitch = pitch - 334;
        if (scaledPitch < 0) {
            scaledPitch = 0;
        } else if (scaledPitch > 100) {
            scaledPitch = 100;
        }
        viewDist = scaledPitch * (ScriptRunner::maxViewDistance - ScriptRunner::minViewDistance) / 100 + ScriptRunner::minViewDistance;
        distance = (viewDist * distance) >> 8;
    }
    scaledPitch = (2048 - camPitch) & 0x7FF;
    viewDist = (2048 - yaw) & 0x7FF;
    int offsetX = 0;
    int offsetZ = distance;
    int offsetY = 0;
    int sin = 0;
    int cos = 0;
    if (scaledPitch != 0) {
        cos = MathUtils::cos[scaledPitch];
        sin = MathUtils::sin[scaledPitch];
        offsetY = (sin * -distance) >> 16;
        offsetZ = (cos * distance) >> 16;
    }
    if (viewDist != 0) {
        sin = MathUtils::sin[viewDist];
        cos = MathUtils::cos[viewDist];
        offsetX = (sin * offsetZ) >> 16;
        offsetZ = (offsetZ * cos) >> 16;
    }
    cameraPitch = camPitch;
    cameraYaw = yaw;
    renderY = y - offsetZ;
    renderX = x - offsetX;
    renderZ = z - offsetY;
}

// static initializers, in Java's textual order
void Camera::clinit() {
    cameraPathData = jvm::JArray<jvm::JArray<jvm::JArray<int> > >(2);
    cameraJitter = jvm::JArray<int>(5);
    cameraAmplitude = jvm::JArray<int>(5);
    cameraFrequency = jvm::JArray<int>(5);
    customCameraActive = jvm::JArray<bool>(5);
}

} // namespace rt4
