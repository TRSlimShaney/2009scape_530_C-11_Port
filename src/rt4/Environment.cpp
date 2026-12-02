// rt4/Environment.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Environment.h"

#include "rt4/Buffer.h"
#include "rt4/FogManager.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Environment -----------------------------------------------------------

// client!li.<init> ()V
Environment::Environment() {
    this->screenColorRgb = FogManager::defaultLightColorRgb;
    this->light1Diffuse = 1.2f;
    this->lightZ = -50;
    this->lightModelAmbient = 1.1523438f;
    this->fogColorRgb = FogManager::defaulFogColorRgb;
    this->lightY = -60;
    this->light0Diffuse = 0.69921875f;
    this->fogDepth = 0;
    this->lightX = -50;
}

// client!li.<init> (Lclient!wa;)V
Environment::Environment(jvm::Ref<Buffer> buffer) {
    jint flag = buffer->g1();
    if ((flag & 0x1) == 0) {
        this->screenColorRgb = FogManager::defaultLightColorRgb;
    } else {
        this->screenColorRgb = buffer->g4();
    }
    if ((flag & 0x2) == 0) {
        this->lightModelAmbient = 1.1523438f;
    } else {
        this->lightModelAmbient = (jfloat)buffer->g2() / 256.0f;
    }
    if ((flag & 0x4) == 0) {
        this->light0Diffuse = 0.69921875f;
    } else {
        this->light0Diffuse = (jfloat)buffer->g2() / 256.0f;
    }
    if ((flag & 0x8) == 0) {
        this->light1Diffuse = 1.2f;
    } else {
        this->light1Diffuse = (jfloat)buffer->g2() / 256.0f;
    }
    if ((flag & 0x10) == 0) {
        this->lightZ = -50;
        this->lightX = -50;
        this->lightY = -60;
    } else {
        this->lightX = buffer->g2b();
        this->lightY = buffer->g2b();
        this->lightZ = buffer->g2b();
    }
    if ((flag & 0x20) == 0) {
        this->fogColorRgb = FogManager::defaulFogColorRgb;
    } else {
        this->fogColorRgb = buffer->g4();
    }
    if ((flag & 0x40) == 0) {
        this->fogDepth = 0;
    } else {
        this->fogDepth = buffer->g2();
    }
}

Environment::~Environment() {
}


} // namespace rt4
