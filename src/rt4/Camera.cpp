// rt4/Camera.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Camera ----------------------------------------------------------------

jvm::JArray<jvm::JArray<jvm::JArray<jint> > > Camera::cameraPathData;
jvm::JArray<jint> Camera::cameraJitter;
jvm::JArray<jint> Camera::cameraAmplitude;
jvm::JArray<jint> Camera::cameraFrequency;
jvm::JArray<jboolean> Camera::customCameraActive;
jdouble Camera::pitchTarget = 128.0;
jdouble Camera::yawTarget = 0.0;
jdouble Camera::pitchAccel = 0.0;
jint Camera::cameraY;
jint Camera::cameraX;
jint Camera::cameraPitch;
jint Camera::cameraYaw;
jint Camera::cameraType;
jint Camera::lookAtSplineIndex = 0;
jint Camera::lookAtPathId = -1;
jint Camera::moveSplineSpeedEnd = 0;
jint Camera::moveSplineSpeedStart = 0;
jint Camera::splineProgress = 0;
jint Camera::moveSplineIndex = 0;
jint Camera::movePathId = -1;
jint Camera::originY;
jint Camera::originX;
jboolean Camera::splineJustFinished = false;
jint Camera::renderX;
jint Camera::renderY;
jint Camera::lockedTargetY;
jint Camera::lockedLookAtX;
jint Camera::lockedLookAtY;
jint Camera::lockedTargetX;
jboolean Camera::splineFinished = false;
jfloat Camera::yawRadians;
jint Camera::ZOOM = 600;
jint Camera::lockedMoveSpeed;
jint Camera::lockedLookAtHeight;
jint Camera::lockedMinStep;
jint Camera::cameraOffsetX = 0;
jint Camera::offsetXDelta = 2;
jint Camera::maxPitchDistance = 0;
jint Camera::cameraOffsetY = 0;
jint Camera::yawDrift = 0;
jint Camera::renderZ;
jfloat Camera::pitchRadians;
jint Camera::lockedTargetHeight;
jint Camera::lockedAngleSpeed;
jint Camera::lockedMinMoveStep;

Camera::Camera() {
}

Camera::~Camera() {
}

jdouble Camera::mod(jdouble a, jdouble b) {
    return std::fmod(((std::fmod(a, b)) + b), b);
}

// client!gn.b (B)V
void Camera::clampCameraAngle() {
    if (Camera::pitchTarget < 128) {
        Camera::pitchTarget = (jdouble)128;
    }
    if (Camera::pitchTarget > 383) {
        Camera::pitchTarget = (jdouble)383;
    }
    Camera::yawTarget = Camera::mod(Camera::yawTarget, 2047.0);
    jint tileX = Camera::cameraX >> 7;
    jint tileY = Camera::cameraY >> 7;
    jint groundHeight = SceneGraph::getTileHeight(Player::plane, Camera::cameraX, Camera::cameraY);
    jint maxHeight = 0;
    jint i = 0;
    if (tileX > 3 && tileY > 3 && tileX < 100 && tileY < 100) {
        for (i = tileX - 4; i <= tileX + 4; i++) {
            for (jint j = tileY - 4; j <= tileY + 4; j++) {
                jint plane = Player::plane;
                if (plane < 3 && (SceneGraph::renderFlags[1][i][j] & 0x2) == 2) {
                    plane++;
                }
                jint heightDiff = (SceneGraph::occlusionHeights[plane][i][j] & 0xFF) * 8 + groundHeight - SceneGraph::tileHeights[plane][i][j];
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
    if (Camera::maxPitchDistance < i) {
        Camera::maxPitchDistance += (i - Camera::maxPitchDistance) / 24;
    } else if (i < Camera::maxPitchDistance) {
        Camera::maxPitchDistance += (i - Camera::maxPitchDistance) / 80;
    }
}

// client!jl.c (I)V
void Camera::updateLockedCamera() {
    jint targetFineY = Camera::lockedTargetY * 128 + 64;
    jint targetFineX = Camera::lockedTargetX * 128 + 64;
    jint targetZ = SceneGraph::getTileHeight(Player::plane, targetFineX, targetFineY) - Camera::lockedTargetHeight;
    if (Camera::lockedMoveSpeed >= 100) {
        Camera::renderX = Camera::lockedTargetX * 128 + 64;
        Camera::renderY = Camera::lockedTargetY * 128 + 64;
        Camera::renderZ = SceneGraph::getTileHeight(Player::plane, Camera::renderX, Camera::renderY) - Camera::lockedTargetHeight;
    } else {
        if (Camera::renderX < targetFineX) {
            Camera::renderX += Camera::lockedMinMoveStep + Camera::lockedMoveSpeed * (targetFineX - Camera::renderX) / 1000;
            if (Camera::renderX > targetFineX) {
                Camera::renderX = targetFineX;
            }
        }
        if (Camera::renderZ < targetZ) {
            Camera::renderZ += (targetZ - Camera::renderZ) * Camera::lockedMoveSpeed / 1000 + Camera::lockedMinMoveStep;
            if (Camera::renderZ > targetZ) {
                Camera::renderZ = targetZ;
            }
        }
        if (Camera::renderX > targetFineX) {
            Camera::renderX -= Camera::lockedMinMoveStep + (Camera::renderX - targetFineX) * Camera::lockedMoveSpeed / 1000;
            if (Camera::renderX < targetFineX) {
                Camera::renderX = targetFineX;
            }
        }
        if (Camera::renderY < targetFineY) {
            Camera::renderY += Camera::lockedMinMoveStep + Camera::lockedMoveSpeed * (targetFineY - Camera::renderY) / 1000;
            if (targetFineY < Camera::renderY) {
                Camera::renderY = targetFineY;
            }
        }
        if (targetZ < Camera::renderZ) {
            Camera::renderZ -= (Camera::renderZ - targetZ) * Camera::lockedMoveSpeed / 1000 + Camera::lockedMinMoveStep;
            if (targetZ > Camera::renderZ) {
                Camera::renderZ = targetZ;
            }
        }
        if (Camera::renderY > targetFineY) {
            Camera::renderY -= Camera::lockedMinMoveStep + (Camera::renderY - targetFineY) * Camera::lockedMoveSpeed / 1000;
            if (targetFineY > Camera::renderY) {
                Camera::renderY = targetFineY;
            }
        }
    }
    targetFineY = Camera::lockedLookAtY * 128 + 64;
    targetFineX = Camera::lockedLookAtX * 128 + 64;
    targetZ = SceneGraph::getTileHeight(Player::plane, targetFineX, targetFineY) - Camera::lockedLookAtHeight;
    jint dz = targetZ - Camera::renderZ;
    jint dy = targetFineY - Camera::renderY;
    jint dx = targetFineX - Camera::renderX;
    jint horizontalDist = jvm::d2i(std::sqrt((jdouble)(dx * dx + dy * dy)));
    jint targetPitch = jvm::d2i((std::atan2((jdouble)dz, (jdouble)horizontalDist) * 325.949)) & 0x7FF;
    if (targetPitch < 128) {
        targetPitch = 128;
    }
    if (targetPitch > 383) {
        targetPitch = 383;
    }
    jint targetYaw = jvm::d2i((-325.949 * std::atan2((jdouble)dx, (jdouble)dy))) & 0x7FF;
    if (Camera::cameraPitch < targetPitch) {
        Camera::cameraPitch += Camera::lockedMinStep + Camera::lockedAngleSpeed * (targetPitch - Camera::cameraPitch) / 1000;
        if (Camera::cameraPitch > targetPitch) {
            Camera::cameraPitch = targetPitch;
        }
    }
    if (Camera::cameraPitch > targetPitch) {
        Camera::cameraPitch -= (Camera::cameraPitch - targetPitch) * Camera::lockedAngleSpeed / 1000 + Camera::lockedMinStep;
        if (Camera::cameraPitch < targetPitch) {
            Camera::cameraPitch = targetPitch;
        }
    }
    jint yawDelta = targetYaw - Camera::cameraYaw;
    if (yawDelta > 1024) {
        yawDelta -= 2048;
    }
    if (yawDelta < -1024) {
        yawDelta += 2048;
    }
    if (yawDelta > 0) {
        Camera::cameraYaw += yawDelta * Camera::lockedAngleSpeed / 1000 + Camera::lockedMinStep;
        Camera::cameraYaw &= 0x7FF;
    }
    if (yawDelta < 0) {
        Camera::cameraYaw -= Camera::lockedAngleSpeed * -yawDelta / 1000 + Camera::lockedMinStep;
        Camera::cameraYaw &= 0x7FF;
    }
    jint yawCheck = targetYaw - Camera::cameraYaw;
    if (yawCheck > 1024) {
        yawCheck -= 2048;
    }
    if (yawCheck < -1024) {
        yawCheck += 2048;
    }
    if ((yawCheck < 0 && yawDelta > 0) || (yawCheck > 0 && yawDelta < 0)) {
        Camera::cameraYaw = targetYaw;
    }
}

// client!da.d (I)V
void Camera::updateLoginScreenCamera() {
    if ((Camera::movePathId == -1) || (Camera::lookAtPathId == -1)) {
        return;
    }
    jint speed = ((Camera::splineProgress * (Camera::moveSplineSpeedEnd - Camera::moveSplineSpeedStart)) >> 16) + Camera::moveSplineSpeedStart;
    jvm::JArray<jfloat> renderCoordinates = jvm::JArray<jfloat>(3);
    Camera::splineProgress += speed;
    if (Camera::splineProgress >= 65535) {
        Camera::splineProgress = 65535;
        Camera::splineJustFinished = !Camera::splineFinished;
        Camera::splineFinished = true;
    } else {
        Camera::splineFinished = false;
        Camera::splineJustFinished = false;
    }
    jfloat t = (jfloat)Camera::splineProgress / 65535.0f;
    jint moveOffset = Camera::moveSplineIndex * 2;
    jint c0 = 0;
    jint c1 = 0;
    jint c2 = 0;
    jint c3 = 0;
    jint c4 = 0;
    jint c5 = 0;
    jint c6 = 0;
    for (jint axis = 0; axis < 3; axis++) {
        c2 = (Camera::cameraPathData[Camera::movePathId][moveOffset + 2][axis] + Camera::cameraPathData[Camera::movePathId][moveOffset + 2][axis] - Camera::cameraPathData[Camera::movePathId][moveOffset + 3][axis]) * 3;
        c3 = Camera::cameraPathData[Camera::movePathId][moveOffset][axis];
        c1 = Camera::cameraPathData[Camera::movePathId][moveOffset + 1][axis] * 3;
        c0 = Camera::cameraPathData[Camera::movePathId][moveOffset][axis] * 3;
        c4 = c1 - c0;
        c5 = c2 + c0 - c1 * 2;
        c6 = Camera::cameraPathData[Camera::movePathId][moveOffset + 2][axis] + c1 - c3 - c2;
        renderCoordinates[axis] = (jfloat)c3 + (((jfloat)c6 * t + (jfloat)c5) * t + (jfloat)c4) * t;
    }
    Camera::renderZ = jvm::f2i(renderCoordinates[1]) * -1;
    Camera::renderX = jvm::f2i(renderCoordinates[0]) - Camera::originX * 128;
    Camera::renderY = jvm::f2i(renderCoordinates[2]) - Camera::originY * 128;
    jvm::JArray<jfloat> lookAtCoords = jvm::JArray<jfloat>(3);
    c0 = Camera::lookAtSplineIndex * 2;
    for (c1 = 0; c1 < 3; c1++) {
        c2 = Camera::cameraPathData[Camera::lookAtPathId][c0][c1] * 3;
        c4 = (Camera::cameraPathData[Camera::lookAtPathId][c0 + 2][c1] + Camera::cameraPathData[Camera::lookAtPathId][c0 + 2][c1] - Camera::cameraPathData[Camera::lookAtPathId][c0 + 3][c1]) * 3;
        c5 = Camera::cameraPathData[Camera::lookAtPathId][c0][c1];
        c3 = Camera::cameraPathData[Camera::lookAtPathId][c0 + 1][c1] * 3;
        c6 = c3 - c2;
        jint quadCoeff = c4 + c2 - c3 * 2;
        jint cubicCoeff = Camera::cameraPathData[Camera::lookAtPathId][c0 + 2][c1] + c3 - c4 - c5;
        lookAtCoords[c1] = (jfloat)c5 + t * (t * (t * (jfloat)cubicCoeff + (jfloat)quadCoeff) + (jfloat)c6);
    }
    jfloat dx = lookAtCoords[0] - renderCoordinates[0];
    jfloat dz = lookAtCoords[2] - renderCoordinates[2];
    jfloat dy = (lookAtCoords[1] - renderCoordinates[1]) * -1.0f;
    jdouble horizontalDist = std::sqrt((jdouble)(dz * dz + dx * dx));
    Camera::pitchRadians = (jfloat)std::atan2((jdouble)dy, horizontalDist);
    Camera::yawRadians = -((jfloat)std::atan2((jdouble)dx, (jdouble)dz));
    Camera::cameraPitch = jvm::d2i(((jdouble)Camera::pitchRadians * 325.949)) & 0x7FF;
    Camera::cameraYaw = jvm::d2i(((jdouble)Camera::yawRadians * 325.949)) & 0x7FF;
}

// client!vd.a (IIIIBI)V
void Camera::setLockedLookAt(jint height, jint tileY, jint minStep, jint tileX, jint angleSpeed) {
    Camera::lockedMinStep = minStep;
    Camera::lockedLookAtY = tileY;
    Camera::lockedAngleSpeed = angleSpeed;
    Camera::lockedLookAtX = tileX;
    Camera::lockedLookAtHeight = height;
    if (Camera::lockedAngleSpeed >= 100) {
        jint fineX = Camera::lockedLookAtX * 128 + 64;
        jint fineY = Camera::lockedLookAtY * 128 + 64;
        jint fineZ = SceneGraph::getTileHeight(Player::plane, fineX, fineY) - Camera::lockedLookAtHeight;
        jint dz = fineZ - Camera::renderZ;
        jint dx = fineX - Camera::renderX;
        jint dy = fineY - Camera::renderY;
        jint horizontalDist = jvm::d2i(std::sqrt((jdouble)(dy * dy + dx * dx)));
        Camera::cameraPitch = jvm::d2i((std::atan2((jdouble)dz, (jdouble)horizontalDist) * 325.949)) & 0x7FF;
        Camera::cameraYaw = jvm::d2i((std::atan2((jdouble)dx, (jdouble)dy) * -325.949)) & 0x7FF;
        if (Camera::cameraPitch < 128) {
            Camera::cameraPitch = 128;
        }
        if (Camera::cameraPitch > 383) {
            Camera::cameraPitch = 383;
        }
    }
    Camera::cameraType = 2;
}

// client!lb.a (ZIIIBII)V
void Camera::setLockedPosition(jboolean initialize, jint minMoveStep, jint height, jint moveSpeed, jint tileY, jint tileX) {
    Camera::lockedMoveSpeed = moveSpeed;
    Camera::lockedTargetHeight = height;
    Camera::lockedTargetX = tileX;
    Camera::lockedMinMoveStep = minMoveStep;
    Camera::lockedTargetY = tileY;
    if (initialize && Camera::lockedMoveSpeed >= 100) {
        Camera::renderX = Camera::lockedTargetX * 128 + 64;
        Camera::renderY = Camera::lockedTargetY * 128 + 64;
        Camera::renderZ = SceneGraph::getTileHeight(Player::plane, Camera::renderX, Camera::renderY) - Camera::lockedTargetHeight;
    }
    Camera::cameraType = 2;
}

// client!cl.e (I)V
void Camera::resetCameraEffects() {
    for (jint i = 0; i < 5; i++) {
        Camera::customCameraActive[i] = false;
    }
    Camera::lockedMinStep = 0;
    Camera::lockedAngleSpeed = 0;
    Camera::movePathId = -1;
    Camera::lookAtPathId = -1;
    Camera::cameraType = 1;
}

// client!uf.a (B)V
void Camera::updatePlayerCamera() {
    // PadSky is not in Java: the player's place unless a controller's cursor is elsewhere
    jint playerX = PadSky::x() + Camera::cameraOffsetX;
    jint playerY = PadSky::y() + Camera::cameraOffsetY;
    if ((Camera::cameraX - playerX < -500) || (Camera::cameraX - playerX > 500) || (Camera::cameraY - playerY < -500) || (Camera::cameraY - playerY > 500)) {
        Camera::cameraX = playerX;
        Camera::cameraY = playerY;
    }
    if (Camera::cameraY != playerY) {
        Camera::cameraY += (playerY - Camera::cameraY) / 16;
    }
    if (Camera::cameraX != playerX) {
        Camera::cameraX += (playerX - Camera::cameraX) / 16;
    }
    if (Preferences::keyboardCameraEnabled) {
        for (jint i = 0; i < InterfaceList::keyQueueSize; i++) {
            jint code = InterfaceList::keyCodes[i];
            if (code == Keyboard::KEY_UP) {
                Camera::pitchTarget += 47;
            } else if (code == Keyboard::KEY_DOWN) {
                Camera::pitchTarget -= 17;
            } else if (code == Keyboard::KEY_LEFT) {
                Camera::yawTarget -= 65;
            } else if (code == Keyboard::KEY_RIGHT) {
                Camera::yawTarget += 191;
            }
        }
        Camera::clampCameraAngle();
    }
}

// client!bh.a (IIIIIIII)V
void Camera::calculateRenderPosition(jint x, jint pitch, jint z, jint distance, jint yaw, jint y, jint camPitch) {
    jint scaledPitch = 0;
    jint viewDist = 0;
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
    jint offsetX = 0;
    jint offsetZ = distance;
    jint offsetY = 0;
    jint sin = 0;
    jint cos = 0;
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
    Camera::cameraPitch = camPitch;
    Camera::cameraYaw = yaw;
    Camera::renderY = y - offsetZ;
    Camera::renderX = x - offsetX;
    Camera::renderZ = z - offsetY;
}

// static initializers, in Java's textual order
void Camera::clinit() {
    cameraPathData = jvm::JArray<jvm::JArray<jvm::JArray<jint> > >(2);
    cameraJitter = jvm::JArray<jint>(5);
    cameraAmplitude = jvm::JArray<jint>(5);
    cameraFrequency = jvm::JArray<jint>(5);
    customCameraActive = jvm::JArray<jboolean>(5);
}


} // namespace rt4
