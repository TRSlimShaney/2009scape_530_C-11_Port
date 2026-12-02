// rt4/GlRenderer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlRenderer.h"

#include <cmath>

#include "rt4/FogManager.h"
#include "rt4/GameShell.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlModel.h"
#include "rt4/GlobalConfig.h"
#include "rt4/JagString.h"
#include "rt4/LightingManager.h"
#include "rt4/MaterialManager.h"
#include "rt4/Preferences.h"
#include "rt4/Rasteriser.h"
#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlRenderer ------------------------------------------------------------

jvm::String GlRenderer::vendor;
jvm::String GlRenderer::renderer;
jfloat GlRenderer::vFOV = 0.0f;
jfloat GlRenderer::hFOV = 0.0f;
jvm::Ref<jext::java_nio_ByteBuffer> GlRenderer::pixelByteBuffer;
jvm::Ref<jext::java_nio_IntBuffer> GlRenderer::pixelIntBuffer;
jvm::JArray<jint> GlRenderer::pixelData;
jfloat GlRenderer::projectionZScale;
jint GlRenderer::maxTextureUnits;
jboolean GlRenderer::bigEndian;
jfloat GlRenderer::projectionZOffset;
jvm::Ref<jext::com_jogamp_opengl_GLContext> GlRenderer::context;
jboolean GlRenderer::extTexture3dSupported;
jvm::Ref<jext::com_jogamp_opengl_GL2> GlRenderer::gl;
jint GlRenderer::maxTextureImageUnits;
jboolean GlRenderer::arbMultisampleSupported;
jint GlRenderer::defaultTextureId;
jint GlRenderer::canvasHeight;
jint GlRenderer::version;
jboolean GlRenderer::arbVboSupported;
jint GlRenderer::maxTextureCoords;
jvm::Ref<jext::com_jogamp_opengl_GLDrawable> GlRenderer::drawable;
jboolean GlRenderer::arbVertexProgramSupported;
jint GlRenderer::canvasWidth;
jboolean GlRenderer::arbTextureCubeMapSupported;
jboolean GlRenderer::textureMatrixModified = false;
jint GlRenderer::animationClock = 0;
jint GlRenderer::textureCombineAlphaMode = 0;
jint GlRenderer::textureCombineRgbMode = 0;
jfloat GlRenderer::depthBias = 0.0f;
jboolean GlRenderer::lightingEnabled = true;
jfloat GlRenderer::projectionDistance = 0.0f;
jboolean GlRenderer::normalArrayEnabled = true;
jboolean GlRenderer::orthographicActive = false;
constexpr jfloat GlRenderer::NEAR_PLANE_SCALE;
jint GlRenderer::textureId = -1;
jboolean GlRenderer::depthTestEnabled = true;
jboolean GlRenderer::enabled = false;
jvm::JArray<jfloat> GlRenderer::matrix;
jboolean GlRenderer::fogEnabled = true;
jvm::Ref<JagString> GlRenderer::RADEON;
jvm::Ref<jext::com_jogamp_nativewindow_awt_JAWTWindow> GlRenderer::window;
jint GlRenderer::leftMargin;
jint GlRenderer::topMargin;
jint GlRenderer::viewportWidth;
jint GlRenderer::viewportHeight;

GlRenderer::GlRenderer() {
}

GlRenderer::~GlRenderer() {
}

// client!tf.a (Ljava/lang/String;)Lclient!na;
jvm::Ref<JagString> GlRenderer::toJagString(jvm::String str) {
    RT4_NOT_PORTED("GlRenderer.toJagString(String)");
    /* Java:
    {
        byte[] bytes;
        bytes = str.getBytes(StandardCharsets.ISO_8859_1);
        return JagString.decodeString(bytes, bytes.length, 0);
    }
    */
}

// client!tf.a (IIII)V
void GlRenderer::setFullscreenCamera(jint nearClip, jint farClip, jint viewportWidth, jint viewportHeight) {
    GlRenderer::setupPerspectiveView(0, 0, GlRenderer::canvasWidth, GlRenderer::canvasHeight, nearClip, farClip, 0.0f, 0.0f, viewportWidth, viewportHeight);
}

// client!tf.a ()V
void GlRenderer::begin2DReplace() {
    MaterialManager::setMaterial(0, 0);
    GlRenderer::setupOrthographic();
    GlRenderer::setTextureCombineRgbMode(1);
    GlRenderer::setTextureCombineAlphaMode(1);
    GlRenderer::setLightingEnabled(false);
    GlRenderer::setDepthTestEnabled(false);
    GlRenderer::setFogEnabled(false);
    GlRenderer::resetTextureMatrix();
}

// client!tf.b ()V
void GlRenderer::resetTextureMatrix() {
    RT4_NOT_PORTED("GlRenderer.resetTextureMatrix()");
    /* Java:
    {
        if (textureMatrixModified) {
            gl.glMatrixMode(GL2.GL_TEXTURE);
            gl.glLoadIdentity();
            gl.glMatrixMode(GL2.GL_MODELVIEW);
            textureMatrixModified = false;
        }
    }
    */
}

// client!tf.c ()V
void GlRenderer::begin2DModulate() {
    MaterialManager::setMaterial(0, 0);
    GlRenderer::setupOrthographic();
    GlRenderer::setTextureCombineRgbMode(0);
    GlRenderer::setTextureCombineAlphaMode(0);
    GlRenderer::setLightingEnabled(false);
    GlRenderer::setDepthTestEnabled(false);
    GlRenderer::setFogEnabled(false);
    GlRenderer::resetTextureMatrix();
}

// client!tf.a (FF)V
void GlRenderer::setDepthBias(jfloat distance, jfloat bias) {
    RT4_NOT_PORTED("GlRenderer.setDepthBias(float, float)");
    /* Java:
    {
        if (orthographicActive || distance == projectionDistance && bias == depthBias) {
            return;
        }
        projectionDistance = distance;
        depthBias = bias;
        if (bias == 0.0F) {
            matrix[10] = projectionZScale;
            matrix[14] = projectionZOffset;
        } else {
            float scale = distance / (bias + distance);
            float scaleSq = scale * scale;
            float zAdjust = -projectionZOffset * (1.0F - scale) * (1.0F - scale) / bias;
            matrix[10] = projectionZScale + zAdjust;
            matrix[14] = projectionZOffset * scaleSq;
        }
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadMatrixf(matrix, 0);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
    }
    */
}

// client!tf.d ()V
void GlRenderer::swapBuffers() {
    RT4_NOT_PORTED("GlRenderer.swapBuffers()");
    /* Java:
    {
        try {
            drawable.swapBuffers();
            readPixels();
        } catch (Exception ex) {
        }
    }
    */
}

void GlRenderer::initializePixelBuffer(jint width, jint height) {
    RT4_NOT_PORTED("GlRenderer.initializePixelBuffer(int, int)");
    /* Java:
    {
        // Allocate ByteBuffer for BGRA pixels (4 bytes per pixel)
        pixelByteBuffer = ByteBuffer.allocateDirect(width * height * 4).order(ByteOrder.nativeOrder());
        pixelIntBuffer = pixelByteBuffer.asIntBuffer();
        pixelData = new int[width * height];
    }
    */
}

void GlRenderer::readPixels() {
    RT4_NOT_PORTED("GlRenderer.readPixels()");
    /* Java:
    {
        // Ensure the pixel buffer is initialized with the correct size
        if (pixelByteBuffer == null || pixelIntBuffer.capacity() != canvasWidth * canvasHeight) {
            initializePixelBuffer(canvasWidth, canvasHeight);
        }

        // Read pixels into the direct ByteBuffer
        gl.glReadPixels(0, 0, canvasWidth, canvasHeight, GL2.GL_BGRA,
                GlRenderer.bigEndian ? GL2.GL_UNSIGNED_INT_8_8_8_8_REV : GL2.GL_UNSIGNED_BYTE,
                pixelByteBuffer);

        // Convert to int array if needed
        pixelIntBuffer.rewind(); // Prepare the IntBuffer for reading
        pixelIntBuffer.get(pixelData, 0, pixelData.length); // Transfer to pixelData array if necessary
    }
    */
}

// client!tf.a (Z)V
void GlRenderer::setFogEnabled(jboolean enabled) {
    RT4_NOT_PORTED("GlRenderer.setFogEnabled(boolean)");
    /* Java:
    {
        if (enabled == fogEnabled) {
            return;
        }
        if (enabled) {
            gl.glEnable(GL2.GL_FOG);
        } else {
            gl.glDisable(GL2.GL_FOG);
        }
        fogEnabled = enabled;
    }
    */
}

// client!tf.e ()V
void GlRenderer::begin2DModulateAlt() {
    MaterialManager::setMaterial(0, 0);
    GlRenderer::setupOrthographic();
    GlRenderer::setTextureCombineRgbMode(0);
    GlRenderer::setTextureCombineAlphaMode(0);
    GlRenderer::setLightingEnabled(false);
    GlRenderer::setDepthTestEnabled(false);
    GlRenderer::setFogEnabled(false);
    GlRenderer::resetTextureMatrix();
}

// client!tf.f ()V
void GlRenderer::initGlState() {
    RT4_NOT_PORTED("GlRenderer.initGlState()");
    /* Java:
    {
        orthographicActive = false;
        gl.glDisable(GL2.GL_TEXTURE_2D);
        textureId = -1;
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_COMBINE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        textureCombineRgbMode = 0;
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_MODULATE);
        textureCombineAlphaMode = 0;
        gl.glEnable(GL2.GL_LIGHTING);
        gl.glEnable(GL2.GL_FOG);
        gl.glEnable(GL2.GL_DEPTH_TEST);
        lightingEnabled = true;
        depthTestEnabled = true;
        fogEnabled = true;
        resetMaterial();
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_COMBINE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_MODULATE);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
        gl.setSwapInterval(0);
        gl.glClearColor(0.0F, 0.0F, 0.0F, 0.0F);
        gl.glShadeModel(GL2.GL_SMOOTH);
        gl.glClearDepth(1.0D);
        gl.glDepthFunc(GL2.GL_LEQUAL);
        enableDepthMask();
        gl.glMatrixMode(GL2.GL_TEXTURE);
        gl.glLoadIdentity();
        gl.glPolygonMode(GL2.GL_FRONT, GL2.GL_FILL);
        gl.glEnable(GL2.GL_CULL_FACE);
        gl.glCullFace(GL2.GL_BACK);
        gl.glEnable(GL2.GL_BLEND);                                        // Enable the OpenGL Blending functionality
        gl.glBlendFunc(GL2.GL_SRC_ALPHA, GL2.GL_ONE_MINUS_SRC_ALPHA);    // Set the blend mode to blend our current RGBA with what is already in the buffer
        gl.glEnable(GL2.GL_ALPHA_TEST);
        gl.glAlphaFunc(GL2.GL_GREATER, 0.0F);
        gl.glEnableClientState(GL2.GL_VERTEX_ARRAY);
        gl.glEnableClientState(GL2.GL_NORMAL_ARRAY);
        normalArrayEnabled = true;
        gl.glEnableClientState(GL2.GL_COLOR_ARRAY);
        gl.glEnableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLoadIdentity();
        FogManager.setup();
        LightingManager.initGlLightParameters();
    }
    */
}

// client!tf.g ()V
void GlRenderer::enableDepthMask() {
    RT4_NOT_PORTED("GlRenderer.enableDepthMask()");
    /* Java:
    {
        gl.glDepthMask(true);
    }
    */
}

// client!tf.b (Z)V
void GlRenderer::setDepthTestEnabled(jboolean enabled) {
    RT4_NOT_PORTED("GlRenderer.setDepthTestEnabled(boolean)");
    /* Java:
    {
        if (enabled == depthTestEnabled) {
            return;
        }
        if (enabled) {
            gl.glEnable(GL2.GL_DEPTH_TEST);
        } else {
            gl.glDisable(GL2.GL_DEPTH_TEST);
        }
        depthTestEnabled = enabled;
    }
    */
}

// client!tf.a (F)V
void GlRenderer::setDepthLayer(jfloat layer) {
    GlRenderer::setDepthBias(3000.0f, layer * 1.5f);
}

// client!tf.h ()V
void GlRenderer::draw() {
    RT4_NOT_PORTED("GlRenderer.draw()");
    /* Java:
    {
        int[] buffers = new int[2];
        gl.glGetIntegerv(GL2.GL_DRAW_BUFFER, buffers, 0);
        gl.glGetIntegerv(GL2.GL_READ_BUFFER, buffers, 1);
        gl.glDrawBuffer(GL2.GL_BACK_LEFT);
        gl.glReadBuffer(GL2.GL_FRONT_LEFT);
        setTextureId(-1);
        gl.glPushAttrib(GL2.GL_ENABLE_BIT);
        gl.glDisable(GL2.GL_FOG);
        gl.glDisable(GL2.GL_BLEND);
        gl.glDisable(GL2.GL_DEPTH_TEST);
        gl.glDisable(GL2.GL_ALPHA_TEST);
        gl.glRasterPos2i(0, 0);
        gl.glCopyPixels(0, 0, canvasWidth, canvasHeight, GL2.GL_COLOR);
        gl.glPopAttrib();
        gl.glDrawBuffer(buffers[0]);
        gl.glReadBuffer(buffers[1]);
    }
    */
}

// client!tf.a (Ljava/awt/Canvas;)V
void GlRenderer::createAndDestroyContext(jvm::Ref<jext::java_awt_Canvas> canvas) {
    RT4_NOT_PORTED("GlRenderer.createAndDestroyContext(Canvas)");
    /* Java:
    {
        try {
            if (!canvas.isDisplayable()) {
                return;
            }
            GLProfile profile = GLProfile.getDefault();

            GLCapabilities glCaps = new GLCapabilities(profile);
            AWTGraphicsConfiguration config = AWTGraphicsConfiguration.create(canvas.getGraphicsConfiguration(), glCaps, glCaps);
            JAWTWindow jawtWindow = NewtFactoryAWT.getNativeWindow(canvas, config);
            GLDrawableFactory glDrawableFactory = GLDrawableFactory.getFactory(profile);
            GLDrawable glDrawable = glDrawableFactory.createGLDrawable(jawtWindow);

            glDrawable.setRealized(true);
            GLContext glContext = glDrawable.createContext(null);
            glContext.makeCurrent();
            glContext.release();
            glContext.destroy();
            glDrawable.setRealized(false);
        } catch (Throwable ex) {
        }
    }
    */
}

// client!tf.i ()V
void GlRenderer::begin2DNoTexture() {
    MaterialManager::setMaterial(0, 0);
    GlRenderer::setupOrthographic();
    GlRenderer::setTextureId(-1);
    GlRenderer::setLightingEnabled(false);
    GlRenderer::setDepthTestEnabled(false);
    GlRenderer::setFogEnabled(false);
    GlRenderer::resetTextureMatrix();
}

// client!tf.j ()V
void GlRenderer::setupOrthographic() {
    RT4_NOT_PORTED("GlRenderer.setupOrthographic()");
    /* Java:
    {
        if (orthographicActive) {
            return;
        }
        gl.glMatrixMode(GL2.GL_PROJECTION);        // Switch to the projection matrix so that we can manipulate how our scene is viewed
        gl.glLoadIdentity();                    // Reset the projection matrix to the identity matrix so that we don't get any artifacts (cleaning up)
        gl.glOrtho(0, canvasWidth, 0, canvasHeight, -1.0D, 1.0D);
        setViewportBounds(0, 0, canvasWidth, canvasHeight);
        gl.glMatrixMode(GL2.GL_MODELVIEW);        // Switch back to the model view matrix, so that we can start drawing shapes correctly
        gl.glLoadIdentity();                    // Reset the projection matrix to the identity matrix so that we don't get any artifacts (cleaning up)
        orthographicActive = true;
    }
    */
}

// client!tf.c (Z)V
void GlRenderer::setLightingEnabled(jboolean enabled) {
    RT4_NOT_PORTED("GlRenderer.setLightingEnabled(boolean)");
    /* Java:
    {
        if (enabled == lightingEnabled) {
            return;
        }
        if (enabled) {
            gl.glEnable(GL2.GL_LIGHTING);
        } else {
            gl.glDisable(GL2.GL_LIGHTING);
        }
        lightingEnabled = enabled;
    }
    */
}

// client!tf.l ()F
jfloat GlRenderer::getDepthBias() {
    return GlRenderer::depthBias;
}

// client!tf.m ()I
jint GlRenderer::checkContext() {
    RT4_NOT_PORTED("GlRenderer.checkContext()");
    /* Java:
    {
        int result = 0;
        vendor = gl.glGetString(GL2.GL_VENDOR);
        renderer = gl.glGetString(GL2.GL_RENDERER);
        String vendor = GlRenderer.vendor.toLowerCase();
        if (vendor.contains("microsoft")) {
            result = 1;
        }
        if (vendor.contains("brian paul") || vendor.contains("mesa")) {
            result |= 0x1;
        }
        String version = gl.glGetString(GL2.GL_VERSION);
        String[] versionParts = version.split("[. ]");
        if (versionParts.length >= 2) {
            try {
                int major = Integer.parseInt(versionParts[0]);
                int minor = Integer.parseInt(versionParts[1]);
                GlRenderer.version = major * 10 + minor;
            } catch (NumberFormatException ex) {
                result |= 0x4;
            }
        } else {
            result |= 0x4;
        }
        if (GlRenderer.version < 12) {
            result |= 0x2;
        }
        if (!gl.isExtensionAvailable("GL_ARB_multitexture")) {
            result |= 0x8;
        }
        if (!gl.isExtensionAvailable("GL_ARB_texture_env_combine")) {
            result |= 0x20;
        }
        int[] data = new int[1];
        gl.glGetIntegerv(GL2.GL_MAX_TEXTURE_UNITS, data, 0);
        maxTextureUnits = data[0];
        gl.glGetIntegerv(GL2.GL_MAX_TEXTURE_COORDS, data, 0);
        maxTextureCoords = data[0];
        gl.glGetIntegerv(GL2.GL_MAX_TEXTURE_IMAGE_UNITS, data, 0);
        maxTextureImageUnits = data[0];
        if (maxTextureUnits < 2 || maxTextureCoords < 2 || maxTextureImageUnits < 2) {
            result |= 0x10;
        }
        if (result != 0) {
            return result;
        }
        bigEndian = ByteOrder.nativeOrder() == ByteOrder.BIG_ENDIAN;
        arbVboSupported = gl.isExtensionAvailable("GL_ARB_vertex_buffer_object");
        arbMultisampleSupported = gl.isExtensionAvailable("GL_ARB_multisample");
        arbTextureCubeMapSupported = gl.isExtensionAvailable("GL_ARB_texture_cube_map");
        arbVertexProgramSupported = gl.isExtensionAvailable("GL_ARB_vertex_program");
        extTexture3dSupported = gl.isExtensionAvailable("GL_EXT_texture3D");
        JagString renderer = toJagString(GlRenderer.renderer).toLowerCase();
        if (renderer.indexOf(RADEON) != -1) {
            int v = 0;
            JagString[] rendererParts = renderer.replaceSlashWithSpace().split(32);
            for (int i = 0; i < rendererParts.length; i++) {
                JagString part = rendererParts[i];
                if (part.length() >= 4 && part.substring(4, 0).isInt()) {
                    v = part.substring(4, 0).parseInt();
                    break;
                }
            }
            if (v >= 7000 && v <= 7999) {
                arbVboSupported = false;
            }
            if (v >= 7000 && v <= 9250) {
                extTexture3dSupported = false;
            }
            GlModel.arbVboSupported = arbVboSupported;
        }
        if (arbVboSupported) {
            try {
                int[] temp = new int[1];
                gl.glGenBuffers(1, temp, 0);
            } catch (Throwable ex) {
                return -4;
            }
        }
        return 0;
    }
    */
}

// client!tf.n ()V
void GlRenderer::clearDepthBuffer() {
    RT4_NOT_PORTED("GlRenderer.clearDepthBuffer()");
    /* Java:
    {
        gl.glClear(GL2.GL_DEPTH_BUFFER_BIT);
    }
    */
}

// client!tf.o ()V
void GlRenderer::quit() {
    RT4_NOT_PORTED("GlRenderer.quit()");
    /* Java:
    {
        if (gl != null) {
            try {
                MaterialManager.quit(); // MaterialManager
            } catch (Throwable ex) {
            }
        }

        if (window != null) {
            if (!window.getLock().isLocked()) {
                window.lockSurface();
            }

            if (context != null) {
                GlCleaner.clear(); // GlCleaner
                try {
                    if (GLContext.getCurrent() == context) {
                        context.release();
                    }
                } catch (Throwable ex) {
                }
                try {
                    context.destroy();
                } catch (Throwable ex) {
                }
            }
        }

        if (drawable != null) {
            try {
                drawable.setRealized(false);
            } catch (Throwable ex) {
            }
        }
        window = null;
        gl = null;
        context = null;
        drawable = null;
        LightingManager.destroy(); // LightingManager
        enabled = false;
    }
    */
}

// client!tf.a (FFF)V
void GlRenderer::translateTextureMatrix(jfloat x, jfloat y, jfloat z) {
    RT4_NOT_PORTED("GlRenderer.translateTextureMatrix(float, float, float)");
    /* Java:
    {
        gl.glMatrixMode(GL2.GL_TEXTURE);
        if (textureMatrixModified) {
            gl.glLoadIdentity();
        }
        gl.glTranslatef(x, y, z);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        textureMatrixModified = true;
    }
    */
}

// client!tf.a (IIIIIIFFII)V
void GlRenderer::setupPerspectiveView(jint x, jint y, jint width, jint height, jint centerX, jint centerY, jfloat pitchRotation, jfloat yawRotation, jint scaleX, jint scaleY) {
    RT4_NOT_PORTED("GlRenderer.setupPerspectiveView(int, int, int, int, int, int, float, float, int, int)");
    /* Java:
    {
        int screenLeft = (x - centerX << 8) / scaleX;
        int screenRight = (x + width - centerX << 8) / scaleX;
        int screenTop = (y - centerY << 8) / scaleY;
        int screenBottom = (y + height - centerY << 8) / scaleY;
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadIdentity();
        setPerspectiveFrustum((float) screenLeft * NEAR_PLANE_SCALE, (float) screenRight * NEAR_PLANE_SCALE, (float) -screenBottom * NEAR_PLANE_SCALE, (float) -screenTop * NEAR_PLANE_SCALE, 50.0F, (float) GlobalConfig.VIEW_DISTANCE);
        setViewportBounds(x, canvasHeight - y - height, width, height);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLoadIdentity();
        gl.glRotatef(180.0F, 1.0F, 0.0F, 0.0F);
        if (pitchRotation != 0.0F) {
            gl.glRotatef(pitchRotation, 1.0F, 0.0F, 0.0F);
        }
        if (yawRotation != 0.0F) {
            gl.glRotatef(yawRotation, 0.0F, 1.0F, 0.0F);
        }
        orthographicActive = false;
        Rasteriser.screenLowerX = screenLeft;
        Rasteriser.screenUpperX = screenRight;
        Rasteriser.screenLowerY = screenTop;
        Rasteriser.screenUpperY = screenBottom;
    }
    */
}

// client!tf.d (Z)V
void GlRenderer::setNormalArrayEnabled(jboolean enabled) {
    RT4_NOT_PORTED("GlRenderer.setNormalArrayEnabled(boolean)");
    /* Java:
    {
        if (enabled == normalArrayEnabled) {
            return;
        }
        if (enabled) {
            gl.glEnableClientState(GL2.GL_NORMAL_ARRAY);
        } else {
            gl.glDisableClientState(GL2.GL_NORMAL_ARRAY);
        }
        normalArrayEnabled = enabled;
    }
    */
}

// client!tf.p ()V
void GlRenderer::restoreLighting() {
    if (Preferences::highDetailLighting) {
        GlRenderer::setLightingEnabled(true);
        GlRenderer::setNormalArrayEnabled(true);
    } else {
        GlRenderer::setLightingEnabled(false);
        GlRenderer::setNormalArrayEnabled(false);
    }
}

// client!tf.a (I)V
void GlRenderer::setTextureCombineAlphaMode(jint mode) {
    RT4_NOT_PORTED("GlRenderer.setTextureCombineAlphaMode(int)");
    /* Java:
    {
        if (mode == textureCombineAlphaMode) {
            return;
        }
        if (mode == 0) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_MODULATE);
        }
        if (mode == 1) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_REPLACE);
        }
        if (mode == 2) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_ADD);
        }
        textureCombineAlphaMode = mode;
    }
    */
}

// client!tf.a (FFFFFF)V
void GlRenderer::setPerspectiveFrustum(jfloat xMin, jfloat xMax, jfloat yMin, jfloat yMax, jfloat nearClip, jfloat farClip) {
    RT4_NOT_PORTED("GlRenderer.setPerspectiveFrustum(float, float, float, float, float, float)");
    /* Java:
    {
        float width = xMax - xMin;
        float height = yMax - yMin;

        hFOV = 2 * (float)Math.atan(width / (2 * nearClip));
        vFOV = 2 * (float)Math.atan(height / (2 * nearClip));
        hFOV = (float)Math.toDegrees(hFOV);
        vFOV = (float)Math.toDegrees(vFOV);

        float nearClip2 = nearClip * 2.0F;
        matrix[0] = nearClip2 / (xMax - xMin);
        matrix[1] = 0.0F;
        matrix[2] = 0.0F;
        matrix[3] = 0.0F;
        matrix[4] = 0.0F;
        matrix[5] = nearClip2 / (yMax - yMin);
        matrix[6] = 0.0F;
        matrix[7] = 0.0F;
        matrix[8] = (xMax + xMin) / (xMax - xMin);
        matrix[9] = (yMax + yMin) / (yMax - yMin);
        matrix[10] = projectionZScale = -(farClip + nearClip) / (farClip - nearClip);
        matrix[11] = -1.0F;
        matrix[12] = 0.0F;
        matrix[13] = 0.0F;
        matrix[14] = projectionZOffset = -(nearClip2 * farClip) / (farClip - nearClip);
        matrix[15] = 0.0F;
        gl.glLoadMatrixf(matrix, 0);
        projectionDistance = 0.0F;
        depthBias = 0.0F;
    }
    */
}

// client!tf.b (I)V
void GlRenderer::clearColorAndDepthBuffers(jint rgb) {
    RT4_NOT_PORTED("GlRenderer.clearColorAndDepthBuffers(int)");
    /* Java:
    {
        gl.glClearColor((float) (rgb >> 16 & 0xFF) / 255.0F, (float) (rgb >> 8 & 0xFF) / 255.0F, (float) (rgb & 0xFF) / 255.0F, 0.0F);
        gl.glClear(GL2.GL_DEPTH_BUFFER_BIT | GL2.GL_COLOR_BUFFER_BIT);
        gl.glClearColor(0.0F, 0.0F, 0.0F, 0.0F);
    }
    */
}

// client!tf.c (I)V
void GlRenderer::setTextureId(jint id) {
    RT4_NOT_PORTED("GlRenderer.setTextureId(int)");
    /* Java:
    {
        if (id == textureId) {
            return;
        }
        if (id == -1) {
            gl.glDisable(GL2.GL_TEXTURE_2D);
        } else {
            if (textureId == -1) {
                gl.glEnable(GL2.GL_TEXTURE_2D);
            }
            gl.glBindTexture(GL2.GL_TEXTURE_2D, id);
        }
        textureId = id;
    }
    */
}

// client!tf.q ()V
void GlRenderer::disableDepthMask() {
    RT4_NOT_PORTED("GlRenderer.disableDepthMask()");
    /* Java:
    {
        gl.glDepthMask(false);
    }
    */
}

// client!tf.r ()F
jfloat GlRenderer::getProjectionDistance() {
    return GlRenderer::projectionDistance;
}

// client!tf.a (Ljava/awt/Canvas;I)I
jint GlRenderer::init(jvm::Ref<jext::java_awt_Canvas> canvas, jint numSamples) {
    RT4_NOT_PORTED("GlRenderer.init(Canvas, int)");
    /* Java:
    {
        try {
            if (!canvas.isDisplayable()) {
                return -1;
            }
            GLProfile profile = GLProfile.get(GLProfile.GL3bc);
            GLCapabilities capabilities = new GLCapabilities(profile);
            if (numSamples > 0) {
                capabilities.setSampleBuffers(true);
                capabilities.setNumSamples(numSamples * 4);
            }
            GLDrawableFactory factory = GLDrawableFactory.getFactory(profile);
            AWTGraphicsConfiguration config = AWTGraphicsConfiguration.create(canvas.getGraphicsConfiguration(), capabilities, capabilities);
            window = NewtFactoryAWT.getNativeWindow(canvas, config);
            if (!window.getLock().isLocked()) {
                window.lockSurface();
            }
            try {
                drawable = factory.createGLDrawable(window);
                drawable.setRealized(true);
            } finally {
                window.unlockSurface();
            }
            int swapBuffersAttempts = 0;
            int result;
            while (true) {
                context = drawable.createContext(null);
                try {
                    result = context.makeCurrent();
                    if (result != 0) {
                        break;
                    }
                } catch (Exception ex) {
                }
                if (swapBuffersAttempts++ > 5) {
                    return -2;
                }
                ThreadUtils.sleep(1000L);
            }
            if (window.getLock().isLocked()) {
                window.unlockSurface();
            }
            gl = GLContext.getCurrentGL().getGL2();
            gl.glLineWidth((float) GameShell.canvasScale);
            enabled = true;
            canvasWidth = canvas.getSize().width;
            canvasHeight = canvas.getSize().height;
            result = checkContext();
            if (result != 0) {
                quit();
                return result;
            }
            initDefaultTexture();
            initGlState();
            gl.glClear(GL2.GL_COLOR_BUFFER_BIT);
            swapBuffersAttempts = 0;
            while (true) {
                try {
                    drawable.swapBuffers();
                    break;
                } catch (Exception ex) {
                    if (swapBuffersAttempts++ > 5) {
                        quit();
                        return -3;
                    }
                    ThreadUtils.sleep(100L);
                }
            }
            gl.glClear(GL2.GL_COLOR_BUFFER_BIT);
            return 0;
        } catch (Throwable ex) {
            quit();
            return -5;
        }
    }
    */
}

// client!tf.a (II)V
void GlRenderer::setCanvasSize(jint width, jint height) {
    GlRenderer::canvasWidth = width;
    GlRenderer::canvasHeight = height;
    GlRenderer::orthographicActive = false;
}

void GlRenderer::setViewportBounds(jint x, jint y, jint width, jint height) {
    GlRenderer::leftMargin = x;
    GlRenderer::topMargin = y;
    GlRenderer::viewportWidth = width;
    GlRenderer::viewportHeight = height;
    GlRenderer::resizeViewport();
}

// client!gi.b ()V
void GlRenderer::resizeViewport() {
    RT4_NOT_PORTED("GlRenderer.resizeViewport()");
    /* Java:
    {
        gl.glViewport((int) (leftMargin * GameShell.canvasScale + GameShell.subpixelX), (int) (topMargin * GameShell.canvasScale + GameShell.subpixelY),
            (int) (viewportWidth * GameShell.canvasScale + GameShell.subpixelX), (int) (viewportHeight * GameShell.canvasScale + GameShell.subpixelY));
    }
    */
}

// client!tf.a (IIIIII)V
void GlRenderer::setupModelPreview(jint centerX, jint centerY, jint zoom, jint depthOffset, jint scaleX, jint scaleY) {
    RT4_NOT_PORTED("GlRenderer.setupModelPreview(int, int, int, int, int, int)");
    /* Java:
    {
        int left = -centerX;
        int right = canvasWidth - centerX;
        int top = -centerY;
        int bottom = canvasHeight - centerY;
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadIdentity();
        float scale = (float) zoom / 512.0F;
        float orthoScaleX = scale * (256.0F / (float) scaleX);
        float orthoScaleY = scale * (256.0F / (float) scaleY);
        gl.glOrtho((float) left * orthoScaleX, (float) right * orthoScaleX, (float) -bottom * orthoScaleY, (float) -top * orthoScaleY, 50 - depthOffset, GlobalConfig.VIEW_DISTANCE - depthOffset);
        setViewportBounds(0, 0, canvasWidth, canvasHeight);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glLoadIdentity();
        gl.glRotatef(180.0F, 1.0F, 0.0F, 0.0F);
        orthographicActive = false;
    }
    */
}

// client!tf.d (I)V
void GlRenderer::setTextureCombineRgbMode(jint mode) {
    RT4_NOT_PORTED("GlRenderer.setTextureCombineRgbMode(int)");
    /* Java:
    {
        if (mode == textureCombineRgbMode) {
            return;
        }
        if (mode == 0) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        }
        if (mode == 1) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_REPLACE);
        }
        if (mode == 2) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_ADD);
        }
        if (mode == 3) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_SUBTRACT);
        }
        if (mode == 4) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_ADD_SIGNED);
        }
        if (mode == 5) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_INTERPOLATE);
        }
        textureCombineRgbMode = mode;
    }
    */
}

// client!tf.s ()V
void GlRenderer::initDefaultTexture() {
    RT4_NOT_PORTED("GlRenderer.initDefaultTexture()");
    /* Java:
    {
        int[] texId = new int[1];
        gl.glGenTextures(1, texId, 0);
        defaultTextureId = texId[0];
        gl.glBindTexture(GL2.GL_TEXTURE_2D, defaultTextureId);
        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, 4, 1, 1, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, IntBuffer.wrap(new int[]{-1}));
        LightingManager.allocateLightArrays();
        MaterialManager.init();
    }
    */
}

// client!gj.b (I)V
void GlRenderer::resetMaterial() {
    MaterialManager::setMaterial(0, 0);
}

// static initializers, in Java's textual order
void GlRenderer::clinit() {
    matrix = jvm::JArray<jfloat>(16);
    RADEON = JagString::parse(jvm::String("radeon"));
}


} // namespace rt4
