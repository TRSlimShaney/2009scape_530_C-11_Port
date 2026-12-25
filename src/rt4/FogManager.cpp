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

jvm::JArray<jvm::JArray<jvm::Ref<Environment> > > FogManager::chunksAtmosphere;
int FogManager::lightX;
int FogManager::lightZ;
int FogManager::targetScreenColor;
float FogManager::targetAmbient;
float FogManager::prevLight0Diffuse;
float FogManager::prevAmbient;
int FogManager::prevFogColor;
int FogManager::prevFogDepth;
float FogManager::targetLight1Diffuse;
int FogManager::fadeProgress = 0;
int FogManager::targetFogDepth;
int FogManager::prevScreenColor;
float FogManager::targetLight0Diffuse;
float FogManager::prevLight1Diffuse;
int FogManager::targetFogColor;
float FogManager::currentLight1Diffuse;
int FogManager::currentScreenColor;
int FogManager::currentFogColor;
float FogManager::currentLight0Diffuse;
float FogManager::currentAmbient;
int FogManager::currentFogDepth;
bool FogManager::instantScreenFade = true;
int FogManager::currentLightZ;
int FogManager::currentLightY;
int FogManager::currentLightX;
float FogManager::lightModelAmbient;
jvm::JArray<float> FogManager::light0Position;
int FogManager::lightColor = -1;
int FogManager::defaulFogColorRgb = 13156520;
float FogManager::light0Diffuse = -1.0f;
float FogManager::light1Diffuse = -1.0f;
jvm::JArray<float> FogManager::fogColor;
jvm::JArray<float> FogManager::light1Position;
int FogManager::defaultLightColorRgb = 16777215;
int FogManager::fogOffset = -1;
int FogManager::fogColorRGB = -1;

FogManager::FogManager() {
}

FogManager::~FogManager() {
}

void FogManager::applyLightPosition() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glLightfv(16384, 4611, light0Position, 0);
    gl->glLightfv(16385, 4611, light1Position, 0);
}

float FogManager::getLight0Diffuse() {
    return light0Diffuse;
}

void FogManager::setLightParams(int color, float ambientMod, float l0Diffuse, float l1Diffuse) {
    if (lightColor == color && FogManager::lightModelAmbient == ambientMod && FogManager::light0Diffuse == l0Diffuse && FogManager::light1Diffuse == l1Diffuse) {
        return;
    }
    lightColor = color;
    lightModelAmbient = ambientMod;
    light0Diffuse = l0Diffuse;
    light1Diffuse = l1Diffuse;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    float red = (float)((color >> 16) & 0xFF) / 255.0f;
    float green = (float)((color >> 8) & 0xFF) / 255.0f;
    float blue = (float)(color & 0xFF) / 255.0f;
    jvm::JArray<float> lightModelAmbientParams = jvm::JArray<float>{ambientMod * red, ambientMod * green, ambientMod * blue, 1.0f};
    gl->glLightModelfv(2899, lightModelAmbientParams, 0);
    jvm::JArray<float> light0Params = jvm::JArray<float>{l0Diffuse * red, l0Diffuse * green, l0Diffuse * blue, 1.0f};
    gl->glLightfv(16384, 4609, light0Params, 0);
    jvm::JArray<float> light1Params = jvm::JArray<float>{-l1Diffuse * red, -l1Diffuse * green, -l1Diffuse * blue, 1.0f};
    gl->glLightfv(16385, 4609, light1Params, 0);
}

void FogManager::setFogParams(int color, int offset) {
    if (fogColorRGB == color && FogManager::fogOffset == offset) {
        return;
    }
    fogColorRGB = color;
    fogOffset = offset;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    fogColor[0] = (float)((color >> 16) & 0xFF) / 255.0f;
    fogColor[1] = (float)((color >> 8) & 0xFF) / 255.0f;
    fogColor[2] = (float)(color & 0xFF) / 255.0f;
    gl->glFogi(2917, 9729);
    gl->glFogf(2914, 0.95f);
    gl->glHint(3156, 4353);
    int fogEnd = GlobalConfig::VIEW_DISTANCE;
    int fogStart = fogEnd - jvm::f2i((GlobalConfig::VIEW_FADE_DISTANCE * 2.0f)) - offset;
    if (fogStart < 50) {
        fogStart = 50;
    }
    gl->glFogf(2915, (float)fogStart);
    gl->glFogf(2916, (float)fogEnd - GlobalConfig::VIEW_FADE_DISTANCE);
    gl->glFogfv(2918, fogColor, 0);
}

void FogManager::setLightPosition(float x, float y, float z) {
    if (light0Position[0] == x && FogManager::light0Position[1] == y && FogManager::light0Position[2] == z) {
        return;
    }
    light0Position[0] = x;
    light0Position[1] = y;
    light0Position[2] = z;
    light1Position[0] = -x;
    light1Position[1] = -y;
    light1Position[2] = -z;
    lightX = jvm::f2i((x * 256.0f / y));
    lightZ = jvm::f2i((z * 256.0f / y));
}

int FogManager::getLightColor() {
    return lightColor;
}

void FogManager::setup() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glColorMaterial(1028, 5634);
    gl->glEnable(2903);
    jvm::JArray<float> light0Params = jvm::JArray<float>{0.0f, 0.0f, 0.0f, 1.0f};
    gl->glLightfv(16384, 4608, light0Params, 0);
    gl->glEnable(16384);
    jvm::JArray<float> light1Params = jvm::JArray<float>{0.0f, 0.0f, 0.0f, 1.0f};
    gl->glLightfv(16385, 4608, light1Params, 0);
    gl->glEnable(16385);
    lightColor = -1;
    fogColorRGB = -1;
    initDefaults();
}

void FogManager::setFogColor(jvm::JArray<float> params) {
    if (params == nullptr) {
        params = fogColor;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glFogfv(2918, params, 0);
}

void FogManager::initDefaults() {
    setLightParams(defaultLightColorRgb, 1.1523438f, 0.69921875f, 1.2f);
    setLightPosition(-50.0f, -60.0f, -50.0f);
    setFogParams(defaulFogColorRgb, 0);
}

float FogManager::getLightingModelAmbient() {
    return lightModelAmbient;
}

void FogManager::init(int brightness) {
    setLightParams(defaultLightColorRgb, ((float)brightness * 0.1f + 0.7f) * 1.1523438f, 0.69921875f, 0.69921875f);
    setLightPosition(-50.0f, -60.0f, -50.0f);
    setFogParams(defaulFogColorRgb, 0);
    applyLightPosition();
}

int FogManager::updateAtmosphere(int delta, int chunkZ, int brightness, int chunkX) {
    if (instantScreenFade) {
        delta = 1000000;
        instantScreenFade = false;
    }
    jvm::Ref<Environment> env = chunksAtmosphere[chunkX][chunkZ];
    float ambient = ((float)brightness * 0.1f + 0.7f) * env->lightModelAmbient;
    float l0Diffuse = env->light0Diffuse;
    int screenColor = env->screenColorRgb;
    int fogDepth = env->fogDepth;
    int envFogColor = env->fogColorRgb;
    if (!Preferences::fogEnabled) {
        fogDepth = 0;
    }
    float l1Diffuse = env->light1Diffuse;
    if ((screenColor != targetScreenColor) || (targetAmbient != ambient) || (targetLight0Diffuse != l0Diffuse) || (l1Diffuse != targetLight1Diffuse) || (targetFogColor != envFogColor) || (targetFogDepth != fogDepth)) {
        targetAmbient = ambient;
        prevLight0Diffuse = currentLight0Diffuse;
        prevAmbient = currentAmbient;
        targetScreenColor = screenColor;
        prevFogColor = currentFogColor;
        prevFogDepth = currentFogDepth;
        targetLight1Diffuse = l1Diffuse;
        fadeProgress = 0;
        prevScreenColor = currentScreenColor;
        targetFogDepth = fogDepth;
        targetLight0Diffuse = l0Diffuse;
        targetFogColor = envFogColor;
        prevLight1Diffuse = currentLight1Diffuse;
    }
    if (fadeProgress < 65536) {
        fadeProgress += delta * 250;
        if (fadeProgress >= 65536) {
            fadeProgress = 65536;
        }
        float progress = (float)fadeProgress / 65536.0f;
        int targetWeight = fadeProgress >> 8;
        int prevWeight = (65536 - fadeProgress) >> 8;
        currentFogColor = (((targetWeight * (targetFogColor & 0xFF00FF) + (prevFogColor & 0xFF00FF) * prevWeight) & -16711936) + ((prevWeight * (prevFogColor & 0xFF00) + (targetFogColor & 0xFF00) * targetWeight) & 0xFF0000)) >> 8;
        float prevProgress = (float)(65536 - fadeProgress) / 65536.0f;
        currentAmbient = prevProgress * prevAmbient + progress * targetAmbient;
        currentLight0Diffuse = prevLight0Diffuse * prevProgress + progress * targetLight0Diffuse;
        currentLight1Diffuse = progress * targetLight1Diffuse + prevProgress * prevLight1Diffuse;
        currentScreenColor = ((((targetScreenColor & 0xFF00) * targetWeight + prevWeight * (prevScreenColor & 0xFF00)) & 0xFF0000) + (((prevScreenColor & 0xFF00FF) * prevWeight + ((targetScreenColor & 0xFF00FF) * targetWeight)) & -16711936)) >> 8;
        currentFogDepth = (targetWeight * targetFogDepth + prevWeight * prevFogDepth) >> 8;
    }
    setLightParams(currentScreenColor, currentAmbient, currentLight0Diffuse, currentLight1Diffuse);
    setFogParams(currentFogColor, currentFogDepth);
    setLightPosition((float)currentLightX, (float)currentLightY, (float)currentLightZ);
    applyLightPosition();
    return currentFogColor;
}

void FogManager::setInstantFade() {
    instantScreenFade = true;
}

void FogManager::setLightPosition(int chunkX, int chunkZ) {
    currentLightX = chunksAtmosphere[chunkZ][chunkX]->lightX;
    currentLightY = chunksAtmosphere[chunkZ][chunkX]->lightY;
    currentLightZ = chunksAtmosphere[chunkZ][chunkX]->lightZ;
    setLightPosition((float)currentLightX, (float)currentLightY, (float)currentLightZ);
}

void FogManager::setDefaultChunksAtmosphere() {
    jvm::Ref<Environment> defaultEnv = jvm::jnew<Environment>();
    for (int x = 0; x < 13; x++) {
        for (int z = 0; z < 13; z++) {
            chunksAtmosphere[x][z] = defaultEnv;
        }
    }
}

// static initializers, in Java's textual order
void FogManager::clinit() {
    chunksAtmosphere = jvm::newArray2D<jvm::Ref<Environment> >(13, 13);
    light0Position = jvm::JArray<float>(4);
    fogColor = jvm::JArray<float>(4);
    light1Position = jvm::JArray<float>(4);
}

} // namespace rt4
