#ifndef RT4_MODELVIEW_H
#define RT4_MODELVIEW_H

#include "core/Arithmetic.h"

namespace rt4 {

// Where the model is on the screen
struct ModelView {
    bool isTurned;
    int yawSin, yawCos;
    int pitchSin, pitchCos, cameraYawSin, cameraYawCos;
    int x, y, z;
    int depth;              // of its middle, from the camera
    int nearest, farthest;  // depth of the box around it
    int zoom, zoomAcross;   // Rasteriser's
    int leanX, leanZ;        // not in the original: how much lower it is for each step along x and z, in 65536ths (LeaningModel)

    // From a place in the model to one seen from the camera
    void apply(int& vx, int& vy, int& vz) const {
        if ((leanX | leanZ) != 0) vy += (vx * leanX + vz * leanZ) >> 16;
        if (isTurned) {
            const Wrapping fromX = vx, fromZ = vz;
            vz = (fromZ * yawCos - fromX * yawSin) >> 16;
            vx = (fromZ * yawSin + fromX * yawCos) >> 16;
        }
        const Wrapping fromX = vx + x, fromY = vy + y, fromZ = vz + z;
        vx = (fromZ * cameraYawSin + fromX * cameraYawCos) >> 16;
        const Wrapping ahead = (fromZ * cameraYawCos - fromX * cameraYawSin) >> 16;
        vy = (fromY * pitchCos - ahead * pitchSin) >> 16;
        vz = (fromY * pitchSin + ahead * pitchCos) >> 16;
        if (zoomAcross != 256) vx = vx * zoomAcross >> 8;
        if (zoom != 256) vy = vy * zoom >> 8;
    }

    // Not in the original: all of that at once and exactly, for a vertex and 1
    void toMatrix(float (&to)[3][4]) const {
        const float part = 1.0f / 65536, scale = (float)zoom / 256, scaleAcross = (float)zoomAcross / 256;
        const float sinPitch = (float)pitchSin * part, cosPitch = (float)pitchCos * part, sinYaw = (float)cameraYawSin * part, cosYaw = (float)cameraYawCos * part;
        const float sinOwn = isTurned ? (float)yawSin * part : 0, cosOwn = isTurned ? (float)yawCos * part : 1;
        for (int i = 0; i < 4; i++) {
            const float beforeX = i == 0, beforeZ = i == 2;
            const float turnedX = beforeZ * sinOwn + beforeX * cosOwn + (i == 3 ? (float)x : 0), turnedZ = beforeZ * cosOwn - beforeX * sinOwn + (i == 3 ? (float)z : 0);
            const float height = i == 1 ? 1 : i == 3 ? (float)y : (float)(i == 0 ? leanX : leanZ) * part, ahead = turnedZ * cosYaw - turnedX * sinYaw;
            to[0][i] = (turnedZ * sinYaw + turnedX * cosYaw) * scaleAcross;
            to[1][i] = (height * cosPitch - ahead * sinPitch) * scale;
            to[2][i] = height * sinPitch + ahead * cosPitch;
        }
    }

    // The z of that
    float distance(int vx, int vy, int vz) const {
        const float part = 1.0f / 65536;
        const float turnedZ = isTurned ? ((float)vz * (float)yawCos - (float)vx * (float)yawSin) * part : (float)vz;
        const float turnedX = isTurned ? ((float)vz * (float)yawSin + (float)vx * (float)yawCos) * part : (float)vx;
        const float lower = ((float)vx * (float)leanX + (float)vz * (float)leanZ) * part;
        const float ahead = ((turnedZ + (float)z) * (float)cameraYawCos - (turnedX + (float)x) * (float)cameraYawSin) * part;
        return (((float)(vy + y) + lower) * (float)pitchSin + ahead * (float)pitchCos) * part;
    }
};

} // namespace rt4

#endif
