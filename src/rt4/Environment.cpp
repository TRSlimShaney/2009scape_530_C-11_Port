#include "rt4/Environment.h"

#include "rt4/Buffer.h"
#include "rt4/FogManager.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Environment::Environment() {
    screenColorRgb = FogManager::defaultLightColorRgb;
    light1Diffuse = 1.2f;
    lightZ = -50;
    lightModelAmbient = 1.1523438f;
    fogColorRgb = FogManager::defaulFogColorRgb;
    lightY = -60;
    light0Diffuse = 0.69921875f;
    fogDepth = 0;
    lightX = -50;
}

Environment::Environment(jvm::Ref<Buffer> buffer) {
    int flag = buffer->g1();
    if ((flag & 0x1) == 0) {
        screenColorRgb = FogManager::defaultLightColorRgb;
    } else {
        screenColorRgb = buffer->g4();
    }
    if ((flag & 0x2) == 0) {
        lightModelAmbient = 1.1523438f;
    } else {
        lightModelAmbient = (float)buffer->g2() / 256.0f;
    }
    if ((flag & 0x4) == 0) {
        light0Diffuse = 0.69921875f;
    } else {
        light0Diffuse = (float)buffer->g2() / 256.0f;
    }
    if ((flag & 0x8) == 0) {
        light1Diffuse = 1.2f;
    } else {
        light1Diffuse = (float)buffer->g2() / 256.0f;
    }
    if ((flag & 0x10) == 0) {
        lightZ = -50;
        lightX = -50;
        lightY = -60;
    } else {
        lightX = buffer->g2b();
        lightY = buffer->g2b();
        lightZ = buffer->g2b();
    }
    if ((flag & 0x20) == 0) {
        fogColorRgb = FogManager::defaulFogColorRgb;
    } else {
        fogColorRgb = buffer->g4();
    }
    if ((flag & 0x40) == 0) {
        fogDepth = 0;
    } else {
        fogDepth = buffer->g2();
    }
}

Environment::~Environment() {
}

} // namespace rt4
