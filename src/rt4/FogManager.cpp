// rt4/FogManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FogManager.h"

#include "rt4/Environment.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/Preferences.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FogManager ------------------------------------------------------------

jvm::JArray<jvm::JArray<jvm::Ref<Environment> > > FogManager::chunksAtmosphere;
jint FogManager::lightX;
jint FogManager::lightZ;
jint FogManager::targetScreenColor;
jfloat FogManager::targetAmbient;
jfloat FogManager::prevLight0Diffuse;
jfloat FogManager::prevAmbient;
jint FogManager::prevFogColor;
jint FogManager::prevFogDepth;
jfloat FogManager::targetLight1Diffuse;
jint FogManager::fadeProgress = 0;
jint FogManager::targetFogDepth;
jint FogManager::prevScreenColor;
jfloat FogManager::targetLight0Diffuse;
jfloat FogManager::prevLight1Diffuse;
jint FogManager::targetFogColor;
jfloat FogManager::currentLight1Diffuse;
jint FogManager::currentScreenColor;
jint FogManager::currentFogColor;
jfloat FogManager::currentLight0Diffuse;
jfloat FogManager::currentAmbient;
jint FogManager::currentFogDepth;
jboolean FogManager::instantScreenFade = true;
jint FogManager::currentLightZ;
jint FogManager::currentLightY;
jint FogManager::currentLightX;
jfloat FogManager::lightModelAmbient;
jvm::JArray<jfloat> FogManager::light0Position;
jint FogManager::lightColor = -1;
jint FogManager::defaulFogColorRgb = 13156520;
jfloat FogManager::light0Diffuse = -1.0f;
jfloat FogManager::light1Diffuse = -1.0f;
jvm::JArray<jfloat> FogManager::fogColor;
jvm::JArray<jfloat> FogManager::light1Position;
jint FogManager::defaultLightColorRgb = 16777215;
jint FogManager::fogOffset = -1;
jint FogManager::fogColorRGB = -1;

FogManager::FogManager() {
}

FogManager::~FogManager() {
}

// client!mk.a ()V
void FogManager::applyLightPosition() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glLightfv(16384, 4611, FogManager::light0Position, 0);
    gl->glLightfv(16385, 4611, FogManager::light1Position, 0);
}

// client!mk.b ()F
jfloat FogManager::getLight0Diffuse() {
    return FogManager::light0Diffuse;
}

// client!mk.a (IFFF)V
void FogManager::setLightParams(jint color, jfloat ambientMod, jfloat l0Diffuse, jfloat l1Diffuse) {
    if (FogManager::lightColor == color && FogManager::lightModelAmbient == ambientMod && FogManager::light0Diffuse == l0Diffuse && FogManager::light1Diffuse == l1Diffuse) {
        return;
    }
    FogManager::lightColor = color;
    FogManager::lightModelAmbient = ambientMod;
    FogManager::light0Diffuse = l0Diffuse;
    FogManager::light1Diffuse = l1Diffuse;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jfloat red = (jfloat)((color >> 16) & 0xFF) / 255.0f;
    jfloat green = (jfloat)((color >> 8) & 0xFF) / 255.0f;
    jfloat blue = (jfloat)(color & 0xFF) / 255.0f;
    jvm::JArray<jfloat> lightModelAmbientParams = jvm::JArray<jfloat>{ambientMod * red, ambientMod * green, ambientMod * blue, 1.0f};
    gl->glLightModelfv(2899, lightModelAmbientParams, 0);
    jvm::JArray<jfloat> light0Params = jvm::JArray<jfloat>{l0Diffuse * red, l0Diffuse * green, l0Diffuse * blue, 1.0f};
    gl->glLightfv(16384, 4609, light0Params, 0);
    jvm::JArray<jfloat> light1Params = jvm::JArray<jfloat>{-l1Diffuse * red, -l1Diffuse * green, -l1Diffuse * blue, 1.0f};
    gl->glLightfv(16385, 4609, light1Params, 0);
}

// client!mk.a (II)V
void FogManager::setFogParams(jint color, jint offset) {
    if (FogManager::fogColorRGB == color && FogManager::fogOffset == offset) {
        return;
    }
    FogManager::fogColorRGB = color;
    FogManager::fogOffset = offset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    FogManager::fogColor[0] = (jfloat)((color >> 16) & 0xFF) / 255.0f;
    FogManager::fogColor[1] = (jfloat)((color >> 8) & 0xFF) / 255.0f;
    FogManager::fogColor[2] = (jfloat)(color & 0xFF) / 255.0f;
    gl->glFogi(2917, 9729);
    gl->glFogf(2914, 0.95f);
    gl->glHint(3156, 4353);
    jint fogEnd = GlobalConfig::VIEW_DISTANCE;
    jint fogStart = fogEnd - jvm::f2i((GlobalConfig::VIEW_FADE_DISTANCE * 2.0f)) - offset;
    if (fogStart < 50) {
        fogStart = 50;
    }
    gl->glFogf(2915, (jfloat)fogStart);
    gl->glFogf(2916, (jfloat)fogEnd - GlobalConfig::VIEW_FADE_DISTANCE);
    gl->glFogfv(2918, FogManager::fogColor, 0);
}

// client!mk.a (FFF)V
void FogManager::setLightPosition(jfloat x, jfloat y, jfloat z) {
    if (FogManager::light0Position[0] == x && FogManager::light0Position[1] == y && FogManager::light0Position[2] == z) {
        return;
    }
    FogManager::light0Position[0] = x;
    FogManager::light0Position[1] = y;
    FogManager::light0Position[2] = z;
    FogManager::light1Position[0] = -x;
    FogManager::light1Position[1] = -y;
    FogManager::light1Position[2] = -z;
    FogManager::lightX = jvm::f2i((x * 256.0f / y));
    FogManager::lightZ = jvm::f2i((z * 256.0f / y));
}

// client!mk.d ()I
jint FogManager::getLightColor() {
    return FogManager::lightColor;
}

// client!mk.e ()V
void FogManager::setup() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glColorMaterial(1028, 5634);
    gl->glEnable(2903);
    jvm::JArray<jfloat> light0Params = jvm::JArray<jfloat>{0.0f, 0.0f, 0.0f, 1.0f};
    gl->glLightfv(16384, 4608, light0Params, 0);
    gl->glEnable(16384);
    jvm::JArray<jfloat> light1Params = jvm::JArray<jfloat>{0.0f, 0.0f, 0.0f, 1.0f};
    gl->glLightfv(16385, 4608, light1Params, 0);
    gl->glEnable(16385);
    FogManager::lightColor = -1;
    FogManager::fogColorRGB = -1;
    FogManager::initDefaults();
}

// client!mk.a ([F)V
void FogManager::setFogColor(jvm::JArray<jfloat> params) {
    if (params == nullptr) {
        params = FogManager::fogColor;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glFogfv(2918, params, 0);
}

// client!mk.f ()V
void FogManager::initDefaults() {
    FogManager::setLightParams(FogManager::defaultLightColorRgb, 1.1523438f, 0.69921875f, 1.2f);
    FogManager::setLightPosition(-50.0f, -60.0f, -50.0f);
    FogManager::setFogParams(FogManager::defaulFogColorRgb, 0);
}

// client!mk.g ()F
jfloat FogManager::getLightingModelAmbient() {
    return FogManager::lightModelAmbient;
}

// client!si.a (IZ)V
void FogManager::init(jint brightness) {
    FogManager::setLightParams(FogManager::defaultLightColorRgb, ((jfloat)brightness * 0.1f + 0.7f) * 1.1523438f, 0.69921875f, 0.69921875f);
    FogManager::setLightPosition(-50.0f, -60.0f, -50.0f);
    FogManager::setFogParams(FogManager::defaulFogColorRgb, 0);
    FogManager::applyLightPosition();
}

// client!i.b (IIIII)I
jint FogManager::updateAtmosphere(jint delta, jint chunkZ, jint brightness, jint chunkX) {
    if (FogManager::instantScreenFade) {
        delta = 1000000;
        FogManager::instantScreenFade = false;
    }
    jvm::Ref<Environment> env = FogManager::chunksAtmosphere[chunkX][chunkZ];
    jfloat ambient = ((jfloat)brightness * 0.1f + 0.7f) * env->lightModelAmbient;
    jfloat l0Diffuse = env->light0Diffuse;
    jint screenColor = env->screenColorRgb;
    jint fogDepth = env->fogDepth;
    jint envFogColor = env->fogColorRgb;
    if (!Preferences::fogEnabled) {
        fogDepth = 0;
    }
    jfloat l1Diffuse = env->light1Diffuse;
    if ((screenColor != FogManager::targetScreenColor) || (FogManager::targetAmbient != ambient) || (FogManager::targetLight0Diffuse != l0Diffuse) || (l1Diffuse != FogManager::targetLight1Diffuse) || (FogManager::targetFogColor != envFogColor) || (FogManager::targetFogDepth != fogDepth)) {
        FogManager::targetAmbient = ambient;
        FogManager::prevLight0Diffuse = FogManager::currentLight0Diffuse;
        FogManager::prevAmbient = FogManager::currentAmbient;
        FogManager::targetScreenColor = screenColor;
        FogManager::prevFogColor = FogManager::currentFogColor;
        FogManager::prevFogDepth = FogManager::currentFogDepth;
        FogManager::targetLight1Diffuse = l1Diffuse;
        FogManager::fadeProgress = 0;
        FogManager::prevScreenColor = FogManager::currentScreenColor;
        FogManager::targetFogDepth = fogDepth;
        FogManager::targetLight0Diffuse = l0Diffuse;
        FogManager::targetFogColor = envFogColor;
        FogManager::prevLight1Diffuse = FogManager::currentLight1Diffuse;
    }
    if (FogManager::fadeProgress < 65536) {
        FogManager::fadeProgress += delta * 250;
        if (FogManager::fadeProgress >= 65536) {
            FogManager::fadeProgress = 65536;
        }
        jfloat progress = (jfloat)FogManager::fadeProgress / 65536.0f;
        jint targetWeight = FogManager::fadeProgress >> 8;
        jint prevWeight = (65536 - FogManager::fadeProgress) >> 8;
        FogManager::currentFogColor = (((targetWeight * (FogManager::targetFogColor & 0xFF00FF) + (FogManager::prevFogColor & 0xFF00FF) * prevWeight) & -16711936) + ((prevWeight * (FogManager::prevFogColor & 0xFF00) + (FogManager::targetFogColor & 0xFF00) * targetWeight) & 0xFF0000)) >> 8;
        jfloat prevProgress = (jfloat)(65536 - FogManager::fadeProgress) / 65536.0f;
        FogManager::currentAmbient = prevProgress * FogManager::prevAmbient + progress * FogManager::targetAmbient;
        FogManager::currentLight0Diffuse = FogManager::prevLight0Diffuse * prevProgress + progress * FogManager::targetLight0Diffuse;
        FogManager::currentLight1Diffuse = progress * FogManager::targetLight1Diffuse + prevProgress * FogManager::prevLight1Diffuse;
        FogManager::currentScreenColor = ((((FogManager::targetScreenColor & 0xFF00) * targetWeight + prevWeight * (FogManager::prevScreenColor & 0xFF00)) & 0xFF0000) + (((FogManager::prevScreenColor & 0xFF00FF) * prevWeight + ((FogManager::targetScreenColor & 0xFF00FF) * targetWeight)) & -16711936)) >> 8;
        FogManager::currentFogDepth = (targetWeight * FogManager::targetFogDepth + prevWeight * FogManager::prevFogDepth) >> 8;
    }
    FogManager::setLightParams(FogManager::currentScreenColor, FogManager::currentAmbient, FogManager::currentLight0Diffuse, FogManager::currentLight1Diffuse);
    FogManager::setFogParams(FogManager::currentFogColor, FogManager::currentFogDepth);
    FogManager::setLightPosition((jfloat)FogManager::currentLightX, (jfloat)FogManager::currentLightY, (jfloat)FogManager::currentLightZ);
    FogManager::applyLightPosition();
    return FogManager::currentFogColor;
}

// client!gm.f (B)V
void FogManager::setInstantFade() {
    FogManager::instantScreenFade = true;
}

// client!fm.a (ZII)V
void FogManager::setLightPosition(jint chunkX, jint chunkZ) {
    FogManager::currentLightX = FogManager::chunksAtmosphere[chunkZ][chunkX]->lightX;
    FogManager::currentLightY = FogManager::chunksAtmosphere[chunkZ][chunkX]->lightY;
    FogManager::currentLightZ = FogManager::chunksAtmosphere[chunkZ][chunkX]->lightZ;
    FogManager::setLightPosition((jfloat)FogManager::currentLightX, (jfloat)FogManager::currentLightY, (jfloat)FogManager::currentLightZ);
}

// client!g.b (I)V
void FogManager::setDefaultChunksAtmosphere() {
    jvm::Ref<Environment> defaultEnv = jvm::jnew<Environment>();
    for (jint x = 0; x < 13; x++) {
        for (jint z = 0; z < 13; z++) {
            FogManager::chunksAtmosphere[x][z] = defaultEnv;
        }
    }
}

// static initializers, in Java's textual order
void FogManager::clinit() {
    chunksAtmosphere = jvm::newArray2D<jvm::Ref<Environment> >(13, 13);
    light0Position = jvm::JArray<jfloat>(4);
    fogColor = jvm::JArray<jfloat>(4);
    light1Position = jvm::JArray<jfloat>(4);
}


} // namespace rt4
