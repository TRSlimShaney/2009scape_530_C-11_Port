#ifndef RT4_GLRENDERER_H
#define RT4_GLRENDERER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class GlRenderer : public jvm::JObject {
public:
    static jvm::String vendor;
    static jvm::String renderer;
    static float vFOV;
    static float hFOV;
    static jvm::Ref<jext::java_nio_ByteBuffer> pixelByteBuffer;
    static jvm::Ref<jext::java_nio_IntBuffer> pixelIntBuffer;
    static jvm::JArray<int> pixelData;
    static float projectionZScale;
    static int maxTextureUnits;
    static bool bigEndian;
    static float projectionZOffset;
    static jvm::Ref<jext::com_jogamp_opengl_GLContext> context;
    static bool extTexture3dSupported;
    static jvm::Ref<jext::com_jogamp_opengl_GL2> gl;
    static int maxTextureImageUnits;
    static bool arbMultisampleSupported;
    static int defaultTextureId;
    static int canvasHeight;
    static int version;
    static bool arbVboSupported;
    static int maxTextureCoords;
    static jvm::Ref<jext::com_jogamp_opengl_GLDrawable> drawable;
    static bool arbVertexProgramSupported;
    static int canvasWidth;
    static bool arbTextureCubeMapSupported;
    static bool textureMatrixModified;
    static int animationClock;
    static int textureCombineAlphaMode;
    static int textureCombineRgbMode;
    static float depthBias;
    static bool lightingEnabled;
    static float projectionDistance;
    static bool normalArrayEnabled;
    static bool orthographicActive;
    static constexpr float NEAR_PLANE_SCALE = 0.09765625f;
    static int textureId;
    static bool depthTestEnabled;
    static bool enabled;
    static jvm::JArray<float> matrix;
    static bool fogEnabled;
    static jvm::Ref<JagString> RADEON;
    static jvm::Ref<jext::com_jogamp_nativewindow_awt_JAWTWindow> window;
    static int leftMargin;
    static int topMargin;
    static int viewportWidth;
    static int viewportHeight;

    GlRenderer();
    virtual ~GlRenderer();

    static jvm::Ref<JagString> toJagString(jvm::String str);
    static void setFullscreenCamera(int nearClip, int farClip, int viewportWidth, int viewportHeight);
    static void begin2DReplace();
    static void resetTextureMatrix();
    static void begin2DModulate();
    static void setDepthBias(float distance, float bias);
    static void antiAliasViewport();  // not in Java: SMAA over the viewport (platform/Smaa.h)
    static void swapBuffers();
    static void initializePixelBuffer(int width, int height);
    static void readPixels();
    static void setFogEnabled(bool enabled);
    static void begin2DModulateAlt();
    static void initGlState();
    static void enableDepthMask();
    static void setDepthTestEnabled(bool enabled);
    static void setDepthLayer(float layer);
    static void draw();
    static void createAndDestroyContext(jvm::Ref<jext::java_awt_Canvas> canvas);
    static void begin2DNoTexture();
    static void setupOrthographic();
    static void setLightingEnabled(bool enabled);
    static float getDepthBias();
    static int checkContext();
    static void clearDepthBuffer();
    static void quit();
    static void translateTextureMatrix(float x, float y, float z);
    static void setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitchRotation, float yawRotation, int scaleX, int scaleY);
    static void setNormalArrayEnabled(bool enabled);
    static void restoreLighting();
    static void setTextureCombineAlphaMode(int mode);
    static void setPerspectiveFrustum(float xMin, float xMax, float yMin, float yMax, float nearClip, float farClip);
    static void clearColorAndDepthBuffers(int rgb);
    static void setTextureId(int id);
    static void disableDepthMask();
    static float getProjectionDistance();
    static int init(jvm::Ref<jext::java_awt_Canvas> canvas, int numSamples);
    static void setCanvasSize(int width, int height);
    static void setViewportBounds(int x, int y, int width, int height);
    static void resizeViewport();
    static void setupModelPreview(int centerX, int centerY, int zoom, int depthOffset, int scaleX, int scaleY);
    static void setTextureCombineRgbMode(int mode);
    static void initDefaultTexture();
    static void resetMaterial();

    static void clinit();
};

} // namespace rt4

#endif
