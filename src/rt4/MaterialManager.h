#ifndef RT4_MATERIALMANAGER_H
#define RT4_MATERIALMANAGER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class MaterialRenderer;

class MaterialManager : public jvm::JObject {
public:
    static constexpr int WATER = 4;
    static int currentType;
    static bool renderingUnderwater;
    static jvm::JArray<jvm::Ref<MaterialRenderer> > renderers;
    static int currentArg;
    static int cameraRenderY;
    static int cameraYaw;
    static int cameraPitch;
    static int cameraRenderX;
    static int cameraRenderZ;
    static bool allows3DTextureMapping;
    static jvm::JArray<int> waterfallTextures;
    static jvm::JArray<int> noise2DTextures;
    static int texture3D;
    static int waterfallTextureId;
    static jvm::Ref<jext::java_nio_ByteBuffer> waterfallNoiseBuffer;
    static jvm::Ref<jext::java_nio_ByteBuffer> textureBuffer;

    MaterialManager();
    virtual ~MaterialManager();

    static void setMaterial(int arg, int type);
    static void resetArgument(int type);
    static int getFlags();
    static void quit();
    static void init();
    static void setCameraTransform(int pitch, int renderY, int renderZ, int renderX, int yaw);
    static void initNoiseTextures();
    static void deleteNoiseTextures();
    static void createNoiseTextures();
    static void uploadNoiseTexture();
    static void uploadWaterfallNoiseTexture();
    static void setUnderwaterFogRange(int range);
};

} // namespace rt4

#endif
