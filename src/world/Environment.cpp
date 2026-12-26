#include "world/Environment.h"

#include "core/Buffer.h"

namespace rt4 {

int Environment::defaultLightColor = 0xFFFFFF;
int Environment::defaultFogColor = 0xC8C0A8;

Environment::Environment(Buffer& buffer) {
    const int present = buffer.g1();
    if ((present & 0x1) != 0) lightColor = buffer.g4();
    if ((present & 0x2) != 0) ambient = (float)buffer.g2() / 256.0f;
    if ((present & 0x4) != 0) sunlight = (float)buffer.g2() / 256.0f;
    if ((present & 0x8) != 0) backlight = (float)buffer.g2() / 256.0f;
    if ((present & 0x10) != 0) {
        lightX = buffer.g2b();
        lightY = buffer.g2b();
        lightZ = buffer.g2b();
    }
    if ((present & 0x20) != 0) fogColor = buffer.g4();
    if ((present & 0x40) != 0) fogDepth = buffer.g2();
}

} // namespace rt4
