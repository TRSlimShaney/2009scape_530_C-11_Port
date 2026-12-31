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
    int zoom;               // Rasteriser's

    // From a place in the model to one seen from the camera
    void apply(int& vx, int& vy, int& vz) const {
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
        if (zoom == 256) return;
        vx = vx * zoom >> 8;
        vy = vy * zoom >> 8;
    }

    // Not in the original: the z of that, exactly
    float distance(int vx, int vy, int vz) const {
        const float part = 1.0f / 65536;
        const float turnedZ = isTurned ? ((float)vz * (float)yawCos - (float)vx * (float)yawSin) * part : (float)vz;
        const float turnedX = isTurned ? ((float)vz * (float)yawSin + (float)vx * (float)yawCos) * part : (float)vx;
        const float ahead = ((turnedZ + (float)z) * (float)cameraYawCos - (turnedX + (float)x) * (float)cameraYawSin) * part;
        return ((float)(vy + y) * (float)pitchSin + ahead * (float)pitchCos) * part;
    }
};

} // namespace rt4

#endif
