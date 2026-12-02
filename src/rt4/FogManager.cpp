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
    RT4_NOT_PORTED("FogManager.applyLightPosition()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_POSITION, light0Position, 0);
        gl.glLightfv(GL2.GL_LIGHT1, GL2.GL_POSITION, light1Position, 0);
    }
    */
}

// client!mk.b ()F
jfloat FogManager::getLight0Diffuse() {
    return FogManager::light0Diffuse;
}

// client!mk.a (IFFF)V
void FogManager::setLightParams(jint color, jfloat ambientMod, jfloat l0Diffuse, jfloat l1Diffuse) {
    RT4_NOT_PORTED("FogManager.setLightParams(int, float, float, float)");
    /* Java:
    {
        if (lightColor == color && lightModelAmbient == ambientMod && light0Diffuse == l0Diffuse && light1Diffuse == l1Diffuse) {
            return;
        }
        lightColor = color;
        lightModelAmbient = ambientMod;
        light0Diffuse = l0Diffuse;
        light1Diffuse = l1Diffuse;
        GL2 gl = GlRenderer.gl;
        float red = (float) (color >> 16 & 0xFF) / 255.0F;
        float green = (float) (color >> 8 & 0xFF) / 255.0F;
        float blue = (float) (color & 0xFF) / 255.0F;
        float[] lightModelAmbientParams = new float[]{ambientMod * red, ambientMod * green, ambientMod * blue, 1.0F};
        gl.glLightModelfv(GL2.GL_LIGHT_MODEL_AMBIENT, lightModelAmbientParams, 0);
        float[] light0Params = new float[]{l0Diffuse * red, l0Diffuse * green, l0Diffuse * blue, 1.0F};
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_DIFFUSE, light0Params, 0);
        float[] light1Params = new float[]{-l1Diffuse * red, -l1Diffuse * green, -l1Diffuse * blue, 1.0F};
        gl.glLightfv(GL2.GL_LIGHT1, GL2.GL_DIFFUSE, light1Params, 0);
    }
    */
}

// client!mk.a (II)V
void FogManager::setFogParams(jint color, jint offset) {
    RT4_NOT_PORTED("FogManager.setFogParams(int, int)");
    /* Java:
    {
        if (fogColorRGB == color && fogOffset == offset) {
            return;
        }
        fogColorRGB = color;
        fogOffset = offset;
        GL2 gl = GlRenderer.gl;
        fogColor[0] = (float) (color >> 16 & 0xFF) / 255.0F;
        fogColor[1] = (float) (color >> 8 & 0xFF) / 255.0F;
        fogColor[2] = (float) (color & 0xFF) / 255.0F;
        gl.glFogi(GL2.GL_FOG_MODE, GL2.GL_LINEAR);
        gl.glFogf(GL2.GL_FOG_DENSITY, 0.95F);
        gl.glHint(GL2.GL_FOG_HINT, GL2.GL_FASTEST);
        int fogEnd = GlobalConfig.VIEW_DISTANCE;
        int fogStart = fogEnd - (int) (GlobalConfig.VIEW_FADE_DISTANCE * 2.0f) - offset;
        if (fogStart < 50) {
            fogStart = 50;
        }
        gl.glFogf(GL2.GL_FOG_START, (float) fogStart);
        gl.glFogf(GL2.GL_FOG_END, (float) fogEnd - GlobalConfig.VIEW_FADE_DISTANCE);
        gl.glFogfv(GL2.GL_FOG_COLOR, fogColor, 0);
    }
    */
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
    RT4_NOT_PORTED("FogManager.setup()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glColorMaterial(GL2.GL_FRONT, GL2.GL_AMBIENT_AND_DIFFUSE);
        gl.glEnable(GL2.GL_COLOR_MATERIAL);
        float[] light0Params = new float[]{0.0F, 0.0F, 0.0F, 1.0F};
        gl.glLightfv(GL2.GL_LIGHT0, GL2.GL_AMBIENT, light0Params, 0);
        gl.glEnable(GL2.GL_LIGHT0);
        float[] light1Params = new float[]{0.0F, 0.0F, 0.0F, 1.0F};
        gl.glLightfv(GL2.GL_LIGHT1, GL2.GL_AMBIENT, light1Params, 0);
        gl.glEnable(GL2.GL_LIGHT1);
        lightColor = -1;
        fogColorRGB = -1;
        initDefaults();
    }
    */
}

// client!mk.a ([F)V
void FogManager::setFogColor(jvm::JArray<jfloat> params) {
    RT4_NOT_PORTED("FogManager.setFogColor(float[])");
    /* Java:
    {
        if (params == null) {
            params = fogColor;
        }
        GL2 gl = GlRenderer.gl;
        gl.glFogfv(GL2.GL_FOG_COLOR, params, 0);
    }
    */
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
