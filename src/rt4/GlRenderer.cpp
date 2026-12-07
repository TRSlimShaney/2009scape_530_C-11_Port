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
    jvm::JArray<jbyte> bytes;
    bytes = jvm::getBytesLatin1(str);
    return JagString::decodeString(bytes, bytes.length(), 0);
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
    if (GlRenderer::textureMatrixModified) {
        GlRenderer::gl->glMatrixMode(5890);
        GlRenderer::gl->glLoadIdentity();
        GlRenderer::gl->glMatrixMode(5888);
        GlRenderer::textureMatrixModified = false;
    }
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
    if (GlRenderer::orthographicActive || (distance == GlRenderer::projectionDistance && bias == GlRenderer::depthBias)) {
        return;
    }
    GlRenderer::projectionDistance = distance;
    GlRenderer::depthBias = bias;
    if (bias == 0.0f) {
        GlRenderer::matrix[10] = GlRenderer::projectionZScale;
        GlRenderer::matrix[14] = GlRenderer::projectionZOffset;
    } else {
        jfloat scale = distance / (bias + distance);
        jfloat scaleSq = scale * scale;
        jfloat zAdjust = -GlRenderer::projectionZOffset * (1.0f - scale) * (1.0f - scale) / bias;
        GlRenderer::matrix[10] = GlRenderer::projectionZScale + zAdjust;
        GlRenderer::matrix[14] = GlRenderer::projectionZOffset * scaleSq;
    }
    GlRenderer::gl->glMatrixMode(5889);
    GlRenderer::gl->glLoadMatrixf(GlRenderer::matrix, 0);
    GlRenderer::gl->glMatrixMode(5888);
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
    GlRenderer::pixelByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(width * height * 4); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
    GlRenderer::pixelIntBuffer = GlRenderer::pixelByteBuffer->asIntBuffer();
    GlRenderer::pixelData = jvm::JArray<jint>(width * height);
}

void GlRenderer::readPixels() {
    if ((GlRenderer::pixelByteBuffer == nullptr) || (GlRenderer::pixelIntBuffer->capacity() != GlRenderer::canvasWidth * GlRenderer::canvasHeight)) {
        GlRenderer::initializePixelBuffer(GlRenderer::canvasWidth, GlRenderer::canvasHeight);
    }
    GlRenderer::gl->glReadPixels(0, 0, GlRenderer::canvasWidth, GlRenderer::canvasHeight, 32993, GlRenderer::bigEndian ? 33639 : 5121, jvm::Ref<jext::java_nio_Buffer>(GlRenderer::pixelByteBuffer));
    GlRenderer::pixelIntBuffer->rewind();
    GlRenderer::pixelIntBuffer->get(GlRenderer::pixelData, 0, GlRenderer::pixelData.length());
}

// client!tf.a (Z)V
void GlRenderer::setFogEnabled(jboolean enabled) {
    if (enabled == GlRenderer::fogEnabled) {
        return;
    }
    if (enabled) {
        GlRenderer::gl->glEnable(2912);
    } else {
        GlRenderer::gl->glDisable(2912);
    }
    GlRenderer::fogEnabled = enabled;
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
    GlRenderer::orthographicActive = false;
    GlRenderer::gl->glDisable(3553);
    GlRenderer::textureId = -1;
    GlRenderer::gl->glTexEnvi(8960, 8704, 34160);
    GlRenderer::gl->glTexEnvi(8960, 34161, 8448);
    GlRenderer::textureCombineRgbMode = 0;
    GlRenderer::gl->glTexEnvi(8960, 34162, 8448);
    GlRenderer::textureCombineAlphaMode = 0;
    GlRenderer::gl->glEnable(2896);
    GlRenderer::gl->glEnable(2912);
    GlRenderer::gl->glEnable(2929);
    GlRenderer::lightingEnabled = true;
    GlRenderer::depthTestEnabled = true;
    GlRenderer::fogEnabled = true;
    GlRenderer::resetMaterial();
    GlRenderer::gl->glActiveTexture(33985);
    GlRenderer::gl->glTexEnvi(8960, 8704, 34160);
    GlRenderer::gl->glTexEnvi(8960, 34161, 8448);
    GlRenderer::gl->glTexEnvi(8960, 34162, 8448);
    GlRenderer::gl->glActiveTexture(33984);
    GlRenderer::gl->setSwapInterval(0);
    GlRenderer::gl->glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    GlRenderer::gl->glShadeModel(7425);
    GlRenderer::gl->glClearDepth(1.0);
    GlRenderer::gl->glDepthFunc(515);
    GlRenderer::enableDepthMask();
    GlRenderer::gl->glMatrixMode(5890);
    GlRenderer::gl->glLoadIdentity();
    GlRenderer::gl->glPolygonMode(1028, 6914);
    GlRenderer::gl->glEnable(2884);
    GlRenderer::gl->glCullFace(1029);
    GlRenderer::gl->glEnable(3042);
    GlRenderer::gl->glBlendFunc(770, 771);
    GlRenderer::gl->glEnable(3008);
    GlRenderer::gl->glAlphaFunc(516, 0.0f);
    GlRenderer::gl->glEnableClientState(32884);
    GlRenderer::gl->glEnableClientState(32885);
    GlRenderer::normalArrayEnabled = true;
    GlRenderer::gl->glEnableClientState(32886);
    GlRenderer::gl->glEnableClientState(32888);
    GlRenderer::gl->glMatrixMode(5888);
    GlRenderer::gl->glLoadIdentity();
    FogManager::setup();
    LightingManager::initGlLightParameters();
}

// client!tf.g ()V
void GlRenderer::enableDepthMask() {
    GlRenderer::gl->glDepthMask(true);
}

// client!tf.b (Z)V
void GlRenderer::setDepthTestEnabled(jboolean enabled) {
    if (enabled == GlRenderer::depthTestEnabled) {
        return;
    }
    if (enabled) {
        GlRenderer::gl->glEnable(2929);
    } else {
        GlRenderer::gl->glDisable(2929);
    }
    GlRenderer::depthTestEnabled = enabled;
}

// client!tf.a (F)V
void GlRenderer::setDepthLayer(jfloat layer) {
    GlRenderer::setDepthBias(3000.0f, layer * 1.5f);
}

// client!tf.h ()V
void GlRenderer::draw() {
    jvm::JArray<jint> buffers = jvm::JArray<jint>(2);
    GlRenderer::gl->glGetIntegerv(3073, buffers, 0);
    GlRenderer::gl->glGetIntegerv(3074, buffers, 1);
    GlRenderer::gl->glDrawBuffer(1026);
    GlRenderer::gl->glReadBuffer(1024);
    GlRenderer::setTextureId(-1);
    GlRenderer::gl->glPushAttrib(8192);
    GlRenderer::gl->glDisable(2912);
    GlRenderer::gl->glDisable(3042);
    GlRenderer::gl->glDisable(2929);
    GlRenderer::gl->glDisable(3008);
    GlRenderer::gl->glRasterPos2i(0, 0);
    GlRenderer::gl->glCopyPixels(0, 0, GlRenderer::canvasWidth, GlRenderer::canvasHeight, 6144);
    GlRenderer::gl->glPopAttrib();
    GlRenderer::gl->glDrawBuffer(buffers[0]);
    GlRenderer::gl->glReadBuffer(buffers[1]);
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
    if (GlRenderer::orthographicActive) {
        return;
    }
    GlRenderer::gl->glMatrixMode(5889);
    GlRenderer::gl->glLoadIdentity();
    GlRenderer::gl->glOrtho((jdouble)0, (jdouble)GlRenderer::canvasWidth, (jdouble)0, (jdouble)GlRenderer::canvasHeight, -1.0, 1.0);
    GlRenderer::setViewportBounds(0, 0, GlRenderer::canvasWidth, GlRenderer::canvasHeight);
    GlRenderer::gl->glMatrixMode(5888);
    GlRenderer::gl->glLoadIdentity();
    GlRenderer::orthographicActive = true;
}

// client!tf.c (Z)V
void GlRenderer::setLightingEnabled(jboolean enabled) {
    if (enabled == GlRenderer::lightingEnabled) {
        return;
    }
    if (enabled) {
        GlRenderer::gl->glEnable(2896);
    } else {
        GlRenderer::gl->glDisable(2896);
    }
    GlRenderer::lightingEnabled = enabled;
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
    GlRenderer::gl->glClear(256);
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
    GlRenderer::gl->glMatrixMode(5890);
    if (GlRenderer::textureMatrixModified) {
        GlRenderer::gl->glLoadIdentity();
    }
    GlRenderer::gl->glTranslatef(x, y, z);
    GlRenderer::gl->glMatrixMode(5888);
    GlRenderer::textureMatrixModified = true;
}

// client!tf.a (IIIIIIFFII)V
void GlRenderer::setupPerspectiveView(jint x, jint y, jint width, jint height, jint centerX, jint centerY, jfloat pitchRotation, jfloat yawRotation, jint scaleX, jint scaleY) {
    jint screenLeft = jvm::idiv(((x - centerX) << 8), scaleX);
    jint screenRight = jvm::idiv(((x + width - centerX) << 8), scaleX);
    jint screenTop = jvm::idiv(((y - centerY) << 8), scaleY);
    jint screenBottom = jvm::idiv(((y + height - centerY) << 8), scaleY);
    GlRenderer::gl->glMatrixMode(5889);
    GlRenderer::gl->glLoadIdentity();
    GlRenderer::setPerspectiveFrustum((jfloat)screenLeft * GlRenderer::NEAR_PLANE_SCALE, (jfloat)screenRight * GlRenderer::NEAR_PLANE_SCALE, (jfloat)(-screenBottom) * GlRenderer::NEAR_PLANE_SCALE, (jfloat)(-screenTop) * GlRenderer::NEAR_PLANE_SCALE, 50.0f, (jfloat)GlobalConfig::VIEW_DISTANCE);
    GlRenderer::setViewportBounds(x, GlRenderer::canvasHeight - y - height, width, height);
    GlRenderer::gl->glMatrixMode(5888);
    GlRenderer::gl->glLoadIdentity();
    GlRenderer::gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    if (pitchRotation != 0.0f) {
        GlRenderer::gl->glRotatef(pitchRotation, 1.0f, 0.0f, 0.0f);
    }
    if (yawRotation != 0.0f) {
        GlRenderer::gl->glRotatef(yawRotation, 0.0f, 1.0f, 0.0f);
    }
    GlRenderer::orthographicActive = false;
    Rasteriser::screenLowerX = screenLeft;
    Rasteriser::screenUpperX = screenRight;
    Rasteriser::screenLowerY = screenTop;
    Rasteriser::screenUpperY = screenBottom;
}

// client!tf.d (Z)V
void GlRenderer::setNormalArrayEnabled(jboolean enabled) {
    if (enabled == GlRenderer::normalArrayEnabled) {
        return;
    }
    if (enabled) {
        GlRenderer::gl->glEnableClientState(32885);
    } else {
        GlRenderer::gl->glDisableClientState(32885);
    }
    GlRenderer::normalArrayEnabled = enabled;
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
    if (mode == GlRenderer::textureCombineAlphaMode) {
        return;
    }
    if (mode == 0) {
        GlRenderer::gl->glTexEnvi(8960, 34162, 8448);
    }
    if (mode == 1) {
        GlRenderer::gl->glTexEnvi(8960, 34162, 7681);
    }
    if (mode == 2) {
        GlRenderer::gl->glTexEnvi(8960, 34162, 260);
    }
    GlRenderer::textureCombineAlphaMode = mode;
}

// client!tf.a (FFFFFF)V
void GlRenderer::setPerspectiveFrustum(jfloat xMin, jfloat xMax, jfloat yMin, jfloat yMax, jfloat nearClip, jfloat farClip) {
    jfloat width = xMax - xMin;
    jfloat height = yMax - yMin;
    GlRenderer::hFOV = 2 * (jfloat)std::atan((jdouble)(width / (2 * nearClip)));
    GlRenderer::vFOV = 2 * (jfloat)std::atan((jdouble)(height / (2 * nearClip)));
    GlRenderer::hFOV = (jfloat)((jdouble)GlRenderer::hFOV * 57.29577951308232);
    GlRenderer::vFOV = (jfloat)((jdouble)GlRenderer::vFOV * 57.29577951308232);
    jfloat nearClip2 = nearClip * 2.0f;
    GlRenderer::matrix[0] = nearClip2 / (xMax - xMin);
    GlRenderer::matrix[1] = 0.0f;
    GlRenderer::matrix[2] = 0.0f;
    GlRenderer::matrix[3] = 0.0f;
    GlRenderer::matrix[4] = 0.0f;
    GlRenderer::matrix[5] = nearClip2 / (yMax - yMin);
    GlRenderer::matrix[6] = 0.0f;
    GlRenderer::matrix[7] = 0.0f;
    GlRenderer::matrix[8] = (xMax + xMin) / (xMax - xMin);
    GlRenderer::matrix[9] = (yMax + yMin) / (yMax - yMin);
    GlRenderer::matrix[10] = GlRenderer::projectionZScale = -(farClip + nearClip) / (farClip - nearClip);
    GlRenderer::matrix[11] = -1.0f;
    GlRenderer::matrix[12] = 0.0f;
    GlRenderer::matrix[13] = 0.0f;
    GlRenderer::matrix[14] = GlRenderer::projectionZOffset = -(nearClip2 * farClip) / (farClip - nearClip);
    GlRenderer::matrix[15] = 0.0f;
    GlRenderer::gl->glLoadMatrixf(GlRenderer::matrix, 0);
    GlRenderer::projectionDistance = 0.0f;
    GlRenderer::depthBias = 0.0f;
}

// client!tf.b (I)V
void GlRenderer::clearColorAndDepthBuffers(jint rgb) {
    GlRenderer::gl->glClearColor((jfloat)((rgb >> 16) & 0xFF) / 255.0f, (jfloat)((rgb >> 8) & 0xFF) / 255.0f, (jfloat)(rgb & 0xFF) / 255.0f, 0.0f);
    GlRenderer::gl->glClear(256 | 16384);
    GlRenderer::gl->glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
}

// client!tf.c (I)V
void GlRenderer::setTextureId(jint id) {
    if (id == GlRenderer::textureId) {
        return;
    }
    if (id == -1) {
        GlRenderer::gl->glDisable(3553);
    } else {
        if (GlRenderer::textureId == -1) {
            GlRenderer::gl->glEnable(3553);
        }
        GlRenderer::gl->glBindTexture(3553, id);
    }
    GlRenderer::textureId = id;
}

// client!tf.q ()V
void GlRenderer::disableDepthMask() {
    GlRenderer::gl->glDepthMask(false);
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
    GlRenderer::gl->glViewport(jvm::d2i((GlRenderer::leftMargin * GameShell::canvasScale + GameShell::subpixelX)), jvm::d2i((GlRenderer::topMargin * GameShell::canvasScale + GameShell::subpixelY)), jvm::d2i((GlRenderer::viewportWidth * GameShell::canvasScale + GameShell::subpixelX)), jvm::d2i((GlRenderer::viewportHeight * GameShell::canvasScale + GameShell::subpixelY)));
}

// client!tf.a (IIIIII)V
void GlRenderer::setupModelPreview(jint centerX, jint centerY, jint zoom, jint depthOffset, jint scaleX, jint scaleY) {
    jint left = -centerX;
    jint right = GlRenderer::canvasWidth - centerX;
    jint top = -centerY;
    jint bottom = GlRenderer::canvasHeight - centerY;
    GlRenderer::gl->glMatrixMode(5889);
    GlRenderer::gl->glLoadIdentity();
    jfloat scale = (jfloat)zoom / 512.0f;
    jfloat orthoScaleX = scale * (256.0f / (jfloat)scaleX);
    jfloat orthoScaleY = scale * (256.0f / (jfloat)scaleY);
    GlRenderer::gl->glOrtho((jdouble)((jfloat)left * orthoScaleX), (jdouble)((jfloat)right * orthoScaleX), (jdouble)((jfloat)(-bottom) * orthoScaleY), (jdouble)((jfloat)(-top) * orthoScaleY), (jdouble)(50 - depthOffset), (jdouble)(GlobalConfig::VIEW_DISTANCE - depthOffset));
    GlRenderer::setViewportBounds(0, 0, GlRenderer::canvasWidth, GlRenderer::canvasHeight);
    GlRenderer::gl->glMatrixMode(5888);
    GlRenderer::gl->glLoadIdentity();
    GlRenderer::gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    GlRenderer::orthographicActive = false;
}

// client!tf.d (I)V
void GlRenderer::setTextureCombineRgbMode(jint mode) {
    if (mode == GlRenderer::textureCombineRgbMode) {
        return;
    }
    if (mode == 0) {
        GlRenderer::gl->glTexEnvi(8960, 34161, 8448);
    }
    if (mode == 1) {
        GlRenderer::gl->glTexEnvi(8960, 34161, 7681);
    }
    if (mode == 2) {
        GlRenderer::gl->glTexEnvi(8960, 34161, 260);
    }
    if (mode == 3) {
        GlRenderer::gl->glTexEnvi(8960, 34161, 34023);
    }
    if (mode == 4) {
        GlRenderer::gl->glTexEnvi(8960, 34161, 34164);
    }
    if (mode == 5) {
        GlRenderer::gl->glTexEnvi(8960, 34161, 34165);
    }
    GlRenderer::textureCombineRgbMode = mode;
}

// client!tf.s ()V
void GlRenderer::initDefaultTexture() {
    jvm::JArray<jint> texId = jvm::JArray<jint>(1);
    GlRenderer::gl->glGenTextures(1, texId, 0);
    GlRenderer::defaultTextureId = texId[0];
    GlRenderer::gl->glBindTexture(3553, GlRenderer::defaultTextureId);
    GlRenderer::gl->glTexImage2D(3553, 0, 4, 1, 1, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_IntBuffer::wrap(jvm::JArray<jint>{-1})));
    LightingManager::allocateLightArrays();
    MaterialManager::init();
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
