// rt4/GlRenderer.java -> C++11. Hand-ported.
#ifndef RT4_GLRENDERER_H
#define RT4_GLRENDERER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class GlRenderer : public jvm::JObject {  // Java class
public:
    static jvm::String vendor;  // client!tf.a Ljava/lang/String;
    static jvm::String renderer;  // client!tf.b Ljava/lang/String;
    static jfloat vFOV;
    static jfloat hFOV;
    static jvm::Ref<jext::java_nio_ByteBuffer> pixelByteBuffer;
    static jvm::Ref<jext::java_nio_IntBuffer> pixelIntBuffer;
    static jvm::JArray<jint> pixelData;
    static jfloat projectionZScale;  // client!tf.c F
    static jint maxTextureUnits;  // client!tf.e I
    static jboolean bigEndian;  // client!tf.f Z
    static jfloat projectionZOffset;  // client!tf.k F
    static jvm::Ref<jext::com_jogamp_opengl_GLContext> context;  // client!tf.p Lgl!javax/media/opengl/GLContext;
    static jboolean extTexture3dSupported;  // client!tf.r Z
    static jvm::Ref<jext::com_jogamp_opengl_GL2> gl;  // client!tf.t Lgl!javax/media/opengl/GL;
    static jint maxTextureImageUnits;  // client!tf.v I
    static jboolean arbMultisampleSupported;  // client!tf.y Z
    static jint defaultTextureId;  // client!tf.z I
    static jint canvasHeight;  // client!tf.A I
    static jint version;  // client!tf.B I
    static jboolean arbVboSupported;  // client!tf.C Z
    static jint maxTextureCoords;  // client!tf.D I
    static jvm::Ref<jext::com_jogamp_opengl_GLDrawable> drawable;  // client!tf.E Lgl!javax/media/opengl/GLDrawable;
    static jboolean arbVertexProgramSupported;  // client!tf.H Z
    static jint canvasWidth;  // client!tf.J I
    static jboolean arbTextureCubeMapSupported;  // client!tf.K Z
    static jboolean textureMatrixModified;  // client!tf.d Z
    static jint animationClock;  // client!tf.g I
    static jint textureCombineAlphaMode;  // client!tf.h I
    static jint textureCombineRgbMode;  // client!tf.i I
    static jfloat depthBias;  // client!tf.j F
    static jboolean lightingEnabled;  // client!tf.l Z
    static jfloat projectionDistance;  // client!tf.m F
    static jboolean normalArrayEnabled;  // client!tf.n Z
    static jboolean orthographicActive;  // client!tf.o Z
    static constexpr jfloat NEAR_PLANE_SCALE = 0.09765625f;  // client!tf.q F
    static jint textureId;  // client!tf.s I
    static jboolean depthTestEnabled;  // client!tf.u Z
    static jboolean enabled;  // client!tf.w Z
    static jvm::JArray<jfloat> matrix;  // client!tf.x [F
    static jboolean fogEnabled;  // client!tf.F Z
    static jvm::Ref<JagString> RADEON;  // client!tf.I Lclient!na;
    static jvm::Ref<jext::com_jogamp_nativewindow_awt_JAWTWindow> window;
    static jint leftMargin;
    static jint topMargin;
    static jint viewportWidth;
    static jint viewportHeight;

    GlRenderer();
    virtual ~GlRenderer();

    static jvm::Ref<JagString> toJagString(jvm::String str);  // client!tf.a (Ljava/lang/String;)Lclient!na;
    static void setFullscreenCamera(jint nearClip, jint farClip, jint viewportWidth, jint viewportHeight);  // client!tf.a (IIII)V
    static void begin2DReplace();  // client!tf.a ()V
    static void resetTextureMatrix();  // client!tf.b ()V
    static void begin2DModulate();  // client!tf.c ()V
    static void setDepthBias(jfloat distance, jfloat bias);  // client!tf.a (FF)V
    static void antiAliasViewport();  // not in Java: SMAA over the viewport (platform/Smaa.h)
    static void swapBuffers();  // client!tf.d ()V
    static void initializePixelBuffer(jint width, jint height);
    static void readPixels();
    static void setFogEnabled(jboolean enabled);  // client!tf.a (Z)V
    static void begin2DModulateAlt();  // client!tf.e ()V
    static void initGlState();  // client!tf.f ()V
    static void enableDepthMask();  // client!tf.g ()V
    static void setDepthTestEnabled(jboolean enabled);  // client!tf.b (Z)V
    static void setDepthLayer(jfloat layer);  // client!tf.a (F)V
    static void draw();  // client!tf.h ()V
    static void createAndDestroyContext(jvm::Ref<jext::java_awt_Canvas> canvas);  // client!tf.a (Ljava/awt/Canvas;)V
    static void begin2DNoTexture();  // client!tf.i ()V
    static void setupOrthographic();  // client!tf.j ()V
    static void setLightingEnabled(jboolean enabled);  // client!tf.c (Z)V
    static jfloat getDepthBias();  // client!tf.l ()F
    static jint checkContext();  // client!tf.m ()I
    static void clearDepthBuffer();  // client!tf.n ()V
    static void quit();  // client!tf.o ()V
    static void translateTextureMatrix(jfloat x, jfloat y, jfloat z);  // client!tf.a (FFF)V
    static void setupPerspectiveView(jint x, jint y, jint width, jint height, jint centerX, jint centerY, jfloat pitchRotation, jfloat yawRotation, jint scaleX, jint scaleY);  // client!tf.a (IIIIIIFFII)V
    static void setNormalArrayEnabled(jboolean enabled);  // client!tf.d (Z)V
    static void restoreLighting();  // client!tf.p ()V
    static void setTextureCombineAlphaMode(jint mode);  // client!tf.a (I)V
    static void setPerspectiveFrustum(jfloat xMin, jfloat xMax, jfloat yMin, jfloat yMax, jfloat nearClip, jfloat farClip);  // client!tf.a (FFFFFF)V
    static void clearColorAndDepthBuffers(jint rgb);  // client!tf.b (I)V
    static void setTextureId(jint id);  // client!tf.c (I)V
    static void disableDepthMask();  // client!tf.q ()V
    static jfloat getProjectionDistance();  // client!tf.r ()F
    static jint init(jvm::Ref<jext::java_awt_Canvas> canvas, jint numSamples);  // client!tf.a (Ljava/awt/Canvas;I)I
    static void setCanvasSize(jint width, jint height);  // client!tf.a (II)V
    static void setViewportBounds(jint x, jint y, jint width, jint height);
    static void resizeViewport();  // client!gi.b ()V
    static void setupModelPreview(jint centerX, jint centerY, jint zoom, jint depthOffset, jint scaleX, jint scaleY);  // client!tf.a (IIIIII)V
    static void setTextureCombineRgbMode(jint mode);  // client!tf.d (I)V
    static void initDefaultTexture();  // client!tf.s ()V
    static void resetMaterial();  // client!gj.b (I)V

    static void clinit();
};

} // namespace rt4

#endif
