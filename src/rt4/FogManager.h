#ifndef RT4_FOGMANAGER_H
#define RT4_FOGMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class Environment;

class FogManager : public jvm::JObject {
public:
    static jvm::JArray<jvm::JArray<jvm::Ref<Environment> > > chunksAtmosphere;
    static int lightX;
    static int lightZ;
    static int targetScreenColor;
    static float targetAmbient;
    static float prevLight0Diffuse;
    static float prevAmbient;
    static int prevFogColor;
    static int prevFogDepth;
    static float targetLight1Diffuse;
    static int fadeProgress;
    static int targetFogDepth;
    static int prevScreenColor;
    static float targetLight0Diffuse;
    static float prevLight1Diffuse;
    static int targetFogColor;
    static float currentLight1Diffuse;
    static int currentScreenColor;
    static int currentFogColor;
    static float currentLight0Diffuse;
    static float currentAmbient;
    static int currentFogDepth;
    static bool instantScreenFade;
    static int currentLightZ;
    static int currentLightY;
    static int currentLightX;
    static float lightModelAmbient;
    static jvm::JArray<float> light0Position;
    static int lightColor;
    static int defaulFogColorRgb;
    static float light0Diffuse;
    static float light1Diffuse;
    static jvm::JArray<float> fogColor;
    static jvm::JArray<float> light1Position;
    static int defaultLightColorRgb;
    static int fogOffset;
    static int fogColorRGB;

    FogManager();
    virtual ~FogManager();

    static void applyLightPosition();
    static float getLight0Diffuse();
    static void setLightParams(int color, float ambientMod, float l0Diffuse, float l1Diffuse);
    static void setFogParams(int color, int offset);
    static void setLightPosition(float x, float y, float z);
    static int getLightColor();
    static void setup();
    static void setFogColor(jvm::JArray<float> params);
    static void initDefaults();
    static float getLightingModelAmbient();
    static void init(int brightness);
    static int updateAtmosphere(int delta, int chunkZ, int brightness, int chunkX);
    static void setInstantFade();
    static void setLightPosition(int chunkX, int chunkZ);
    static void setDefaultChunksAtmosphere();

    static void clinit();
};

} // namespace rt4

#endif
