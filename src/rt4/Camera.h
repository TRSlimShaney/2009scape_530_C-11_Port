#ifndef RT4_CAMERA_H
#define RT4_CAMERA_H

#include "jvm/jvm.h"

namespace rt4 {

class Camera : public jvm::JObject {
public:
    static JArray<JArray<JArray<int>>> cameraPathData;
    static JArray<int> cameraJitter;
    static JArray<int> cameraAmplitude;
    static JArray<int> cameraFrequency;
    static JArray<bool> customCameraActive;
    static double pitchTarget;
    static double yawTarget;
    static double pitchAccel;
    static int cameraY;
    static int cameraX;
    static int cameraPitch;
    static int cameraYaw;
    static int cameraType;
    static int lookAtSplineIndex;
    static int lookAtPathId;
    static int moveSplineSpeedEnd;
    static int moveSplineSpeedStart;
    static int splineProgress;
    static int moveSplineIndex;
    static int movePathId;
    static int originY;
    static int originX;
    static bool splineJustFinished;
    static int renderX;
    static int renderY;
    static int lockedTargetY;
    static int lockedLookAtX;
    static int lockedLookAtY;
    static int lockedTargetX;
    static bool splineFinished;
    static float yawRadians;
    static int ZOOM;
    static int lockedMoveSpeed;
    static int lockedLookAtHeight;
    static int lockedMinStep;
    static int cameraOffsetX;
    static int offsetXDelta;
    static int maxPitchDistance;
    static int cameraOffsetY;
    static int yawDrift;
    static int renderZ;
    static float pitchRadians;
    static int lockedTargetHeight;
    static int lockedAngleSpeed;
    static int lockedMinMoveStep;

    Camera();
    virtual ~Camera();

    static double mod(double a, double b);
    static void clampCameraAngle();
    static void updateLockedCamera();
    static void updateLoginScreenCamera();
    static void setLockedLookAt(int height, int tileY, int minStep, int tileX, int angleSpeed);
    static void setLockedPosition(bool initialize, int minMoveStep, int height, int moveSpeed, int tileY, int tileX);
    static void resetCameraEffects();
    static void updatePlayerCamera();
    static void calculateRenderPosition(int x, int pitch, int z, int distance, int yaw, int y, int camPitch);

    static void clinit();
};

} // namespace rt4

#endif
