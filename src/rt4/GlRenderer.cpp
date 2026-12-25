#include "rt4/GlRenderer.h"
#include "platform/Smaa.h"

#include <cmath>
#include <vector>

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

jvm::String GlRenderer::vendor;
jvm::String GlRenderer::renderer;
float GlRenderer::vFOV = 0.0f;
float GlRenderer::hFOV = 0.0f;
jvm::Ref<jext::java_nio_ByteBuffer> GlRenderer::pixelByteBuffer;
jvm::Ref<jext::java_nio_IntBuffer> GlRenderer::pixelIntBuffer;
jvm::JArray<int> GlRenderer::pixelData;
float GlRenderer::projectionZScale;
int GlRenderer::maxTextureUnits;
bool GlRenderer::bigEndian;
float GlRenderer::projectionZOffset;
jvm::Ref<jext::com_jogamp_opengl_GLContext> GlRenderer::context;
bool GlRenderer::extTexture3dSupported;
jvm::Ref<jext::com_jogamp_opengl_GL2> GlRenderer::gl;
int GlRenderer::maxTextureImageUnits;
bool GlRenderer::arbMultisampleSupported;
int GlRenderer::defaultTextureId;
int GlRenderer::canvasHeight;
int GlRenderer::version;
bool GlRenderer::arbVboSupported;
int GlRenderer::maxTextureCoords;
jvm::Ref<jext::com_jogamp_opengl_GLDrawable> GlRenderer::drawable;
bool GlRenderer::arbVertexProgramSupported;
int GlRenderer::canvasWidth;
bool GlRenderer::arbTextureCubeMapSupported;
bool GlRenderer::textureMatrixModified = false;
int GlRenderer::animationClock = 0;
int GlRenderer::textureCombineAlphaMode = 0;
int GlRenderer::textureCombineRgbMode = 0;
float GlRenderer::depthBias = 0.0f;
bool GlRenderer::lightingEnabled = true;
float GlRenderer::projectionDistance = 0.0f;
bool GlRenderer::normalArrayEnabled = true;
bool GlRenderer::orthographicActive = false;
constexpr float GlRenderer::NEAR_PLANE_SCALE;
int GlRenderer::textureId = -1;
bool GlRenderer::depthTestEnabled = true;
bool GlRenderer::enabled = false;
jvm::JArray<float> GlRenderer::matrix;
bool GlRenderer::fogEnabled = true;
jvm::Ref<JagString> GlRenderer::RADEON;
jvm::Ref<jext::com_jogamp_nativewindow_awt_JAWTWindow> GlRenderer::window;
int GlRenderer::leftMargin;
int GlRenderer::topMargin;
int GlRenderer::viewportWidth;
int GlRenderer::viewportHeight;

GlRenderer::GlRenderer() {
}

GlRenderer::~GlRenderer() {
}

jvm::Ref<JagString> GlRenderer::toJagString(jvm::String str) {
    jvm::JArray<int8_t> bytes;
    bytes = jvm::getBytesLatin1(str);
    return JagString::decodeString(bytes, bytes.length(), 0);
}

void GlRenderer::setFullscreenCamera(int nearClip, int farClip, int viewportWidth, int viewportHeight) {
    setupPerspectiveView(0, 0, canvasWidth, canvasHeight, nearClip, farClip, 0.0f, 0.0f, viewportWidth, viewportHeight);
}

void GlRenderer::begin2DReplace() {
    MaterialManager::setMaterial(0, 0);
    setupOrthographic();
    setTextureCombineRgbMode(1);
    setTextureCombineAlphaMode(1);
    setLightingEnabled(false);
    setDepthTestEnabled(false);
    setFogEnabled(false);
    resetTextureMatrix();
}

void GlRenderer::resetTextureMatrix() {
    if (textureMatrixModified) {
        gl->glMatrixMode(5890);
        gl->glLoadIdentity();
        gl->glMatrixMode(5888);
        textureMatrixModified = false;
    }
}

void GlRenderer::begin2DModulate() {
    MaterialManager::setMaterial(0, 0);
    setupOrthographic();
    setTextureCombineRgbMode(0);
    setTextureCombineAlphaMode(0);
    setLightingEnabled(false);
    setDepthTestEnabled(false);
    setFogEnabled(false);
    resetTextureMatrix();
}

void GlRenderer::setDepthBias(float distance, float bias) {
    if (orthographicActive || (distance == projectionDistance && bias == depthBias)) {
        return;
    }
    projectionDistance = distance;
    depthBias = bias;
    if (bias == 0.0f) {
        matrix[10] = projectionZScale;
        matrix[14] = projectionZOffset;
    } else {
        float scale = distance / (bias + distance);
        float scaleSq = scale * scale;
        float zAdjust = -projectionZOffset * (1.0f - scale) * (1.0f - scale) / bias;
        matrix[10] = projectionZScale + zAdjust;
        matrix[14] = projectionZOffset * scaleSq;
    }
    gl->glMatrixMode(5889);
    gl->glLoadMatrixf(matrix, 0);
    gl->glMatrixMode(5888);
}

void GlRenderer::swapBuffers() {
    try {
        drawable->swapBuffers();
        // Java also copies the finished frame back here (readPixels) for its plugins. This port has no
        // plugins and nothing else reads it, and the copy took 5 ms of every frame.
    } catch (const jvm::Exception&) {
    }
}

void GlRenderer::initializePixelBuffer(int width, int height) {
    pixelByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(width * height * 4); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
    pixelIntBuffer = pixelByteBuffer->asIntBuffer();
    pixelData = jvm::JArray<int>(width * height);
}

void GlRenderer::readPixels() {
    if ((pixelByteBuffer == nullptr) || (pixelIntBuffer->capacity() != canvasWidth * canvasHeight)) {
        initializePixelBuffer(canvasWidth, canvasHeight);
    }
    gl->glReadPixels(0, 0, canvasWidth, canvasHeight, 32993, bigEndian ? 33639 : 5121, jvm::Ref<jext::java_nio_Buffer>(pixelByteBuffer));
    pixelIntBuffer->rewind();
    pixelIntBuffer->get(pixelData, 0, pixelData.length());
}

void GlRenderer::setFogEnabled(bool enabled) {
    if (enabled == fogEnabled) {
        return;
    }
    if (enabled) {
        gl->glEnable(2912);
    } else {
        gl->glDisable(2912);
    }
    fogEnabled = enabled;
}

void GlRenderer::begin2DModulateAlt() {
    MaterialManager::setMaterial(0, 0);
    setupOrthographic();
    setTextureCombineRgbMode(0);
    setTextureCombineAlphaMode(0);
    setLightingEnabled(false);
    setDepthTestEnabled(false);
    setFogEnabled(false);
    resetTextureMatrix();
}

void GlRenderer::initGlState() {
    orthographicActive = false;
    gl->glDisable(3553);
    textureId = -1;
    gl->glTexEnvi(8960, 8704, 34160);
    gl->glTexEnvi(8960, 34161, 8448);
    textureCombineRgbMode = 0;
    gl->glTexEnvi(8960, 34162, 8448);
    textureCombineAlphaMode = 0;
    gl->glEnable(2896);
    gl->glEnable(2912);
    gl->glEnable(2929);
    lightingEnabled = true;
    depthTestEnabled = true;
    fogEnabled = true;
    resetMaterial();
    gl->glActiveTexture(33985);
    gl->glTexEnvi(8960, 8704, 34160);
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34162, 8448);
    gl->glActiveTexture(33984);
    gl->setSwapInterval(0);
    gl->glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    gl->glShadeModel(7425);
    gl->glClearDepth(1.0);
    gl->glDepthFunc(515);
    enableDepthMask();
    gl->glMatrixMode(5890);
    gl->glLoadIdentity();
    gl->glPolygonMode(1028, 6914);
    gl->glEnable(2884);
    gl->glCullFace(1029);
    gl->glEnable(3042);
    gl->glBlendFunc(770, 771);
    gl->glEnable(3008);
    gl->glAlphaFunc(516, 0.0f);
    gl->glEnableClientState(32884);
    gl->glEnableClientState(32885);
    normalArrayEnabled = true;
    gl->glEnableClientState(32886);
    gl->glEnableClientState(32888);
    gl->glMatrixMode(5888);
    gl->glLoadIdentity();
    FogManager::setup();
    LightingManager::initGlLightParameters();
}

void GlRenderer::enableDepthMask() {
    gl->glDepthMask(true);
}

void GlRenderer::setDepthTestEnabled(bool enabled) {
    if (enabled == depthTestEnabled) {
        return;
    }
    if (enabled) {
        gl->glEnable(2929);
    } else {
        gl->glDisable(2929);
    }
    depthTestEnabled = enabled;
}

void GlRenderer::setDepthLayer(float layer) {
    setDepthBias(3000.0f, layer * 1.5f);
}

void GlRenderer::draw() {
    jvm::JArray<int> buffers = jvm::JArray<int>(2);
    gl->glGetIntegerv(3073, buffers, 0);
    gl->glGetIntegerv(3074, buffers, 1);
    gl->glDrawBuffer(1026);
    gl->glReadBuffer(1024);
    setTextureId(-1);
    gl->glPushAttrib(8192);
    gl->glDisable(2912);
    gl->glDisable(3042);
    gl->glDisable(2929);
    gl->glDisable(3008);
    gl->glRasterPos2i(0, 0);
    gl->glCopyPixels(0, 0, GameShell::windowX(canvasWidth), GameShell::windowY(canvasHeight), 6144);
    gl->glPopAttrib();
    gl->glDrawBuffer(buffers[0]);
    gl->glReadBuffer(buffers[1]);
}

void GlRenderer::createAndDestroyContext(jvm::Ref<jext::java_awt_Canvas> canvas) {
    // JOGL: GLProfile.getDefault(), GLCapabilities, AWTGraphicsConfiguration, NewtFactoryAWT and the
    // drawable factory collapse into GLDrawable::create (platform/jogl.h). Java asks for the default
    // capabilities; -1 keeps the window's pixel format instead, since a different sample count
    // would mean recreating the window only to make this throwaway context.
    try {
        if (!canvas->isDisplayable()) {
            return;
        }
        jvm::Ref<jext::com_jogamp_opengl_GLDrawable> glDrawable = jext::com_jogamp_opengl_GLDrawable::create(canvas, -1);
        glDrawable->setRealized(true);
        jvm::Ref<jext::com_jogamp_opengl_GLContext> glContext = glDrawable->createContext(nullptr);
        glContext->makeCurrent();
        glContext->release();
        glContext->destroy();
        glDrawable->setRealized(false);
    } catch (const jvm::Throwable&) {
    }
}

void GlRenderer::begin2DNoTexture() {
    MaterialManager::setMaterial(0, 0);
    setupOrthographic();
    setTextureId(-1);
    setLightingEnabled(false);
    setDepthTestEnabled(false);
    setFogEnabled(false);
    resetTextureMatrix();
}

void GlRenderer::setupOrthographic() {
    if (orthographicActive) {
        return;
    }
    gl->glMatrixMode(5889);
    gl->glLoadIdentity();
    gl->glOrtho((double)0, (double)canvasWidth, (double)0, (double)canvasHeight, -1.0, 1.0);
    setViewportBounds(0, 0, canvasWidth, canvasHeight);
    gl->glMatrixMode(5888);
    gl->glLoadIdentity();
    orthographicActive = true;
}

void GlRenderer::setLightingEnabled(bool enabled) {
    if (enabled == lightingEnabled) {
        return;
    }
    if (enabled) {
        gl->glEnable(2896);
    } else {
        gl->glDisable(2896);
    }
    lightingEnabled = enabled;
}

float GlRenderer::getDepthBias() {
    return depthBias;
}

int GlRenderer::checkContext() {
    int result = 0;
    GlRenderer::vendor = gl->glGetString(7936);
    GlRenderer::renderer = gl->glGetString(7937);
    jvm::String vendor = jvm::toLowerCase(GlRenderer::vendor);
    if (vendor.find("microsoft") != jvm::String::npos) {
        result = 1;
    }
    if (vendor.find("brian paul") != jvm::String::npos || vendor.find("mesa") != jvm::String::npos) {
        result |= 0x1;
    }
    jvm::String version = gl->glGetString(7938);
    // version.split("[. ]"): Java drops trailing empty strings
    std::vector<jvm::String> versionParts;
    {
        jvm::String part;
        for (size_t i = 0; i <= version.size(); i++) {
            if (i == version.size() || version[i] == '.' || version[i] == ' ') {
                versionParts.push_back(part);
                part.clear();
            } else {
                part += version[i];
            }
        }
        while (!versionParts.empty() && versionParts.back().empty()) {
            versionParts.pop_back();
        }
    }
    if (versionParts.size() >= 2) {
        try {
            int major = jvm::parseInt(versionParts[0]);
            int minor = jvm::parseInt(versionParts[1]);
            GlRenderer::version = major * 10 + minor;
        } catch (const jvm::NumberFormatException&) {
            result |= 0x4;
        }
    } else {
        result |= 0x4;
    }
    if (GlRenderer::version < 12) {
        result |= 0x2;
    }
    if (!gl->isExtensionAvailable("GL_ARB_multitexture")) {
        result |= 0x8;
    }
    if (!gl->isExtensionAvailable("GL_ARB_texture_env_combine")) {
        result |= 0x20;
    }
    jvm::JArray<int> data(1);
    gl->glGetIntegerv(34018, data, 0);
    maxTextureUnits = data[0];
    gl->glGetIntegerv(34929, data, 0);
    maxTextureCoords = data[0];
    gl->glGetIntegerv(34930, data, 0);
    maxTextureImageUnits = data[0];
    if (maxTextureUnits < 2 || maxTextureCoords < 2 || maxTextureImageUnits < 2) {
        result |= 0x10;
    }
    if (result != 0) {
        return result;
    }
    bigEndian = jext::java_nio_ByteOrder::nativeOrder().get() == jext::java_nio_ByteOrder::bigEndian().get();
    arbVboSupported = gl->isExtensionAvailable("GL_ARB_vertex_buffer_object");
    arbMultisampleSupported = gl->isExtensionAvailable("GL_ARB_multisample");
    arbTextureCubeMapSupported = gl->isExtensionAvailable("GL_ARB_texture_cube_map");
    arbVertexProgramSupported = gl->isExtensionAvailable("GL_ARB_vertex_program");
    extTexture3dSupported = gl->isExtensionAvailable("GL_EXT_texture3D");
    jvm::Ref<JagString> renderer = toJagString(GlRenderer::renderer)->toLowerCase();
    if (renderer->indexOf(RADEON) != -1) {
        int v = 0;
        jvm::JArray<jvm::Ref<JagString> > rendererParts = renderer->replaceSlashWithSpace()->split(32);
        for (int i = 0; i < rendererParts.length(); i++) {
            jvm::Ref<JagString> part = rendererParts[i];
            if (part->length() >= 4 && part->substring(4, 0)->isInt()) {
                v = part->substring(4, 0)->parseInt();
                break;
            }
        }
        if (v >= 7000 && v <= 7999) {
            arbVboSupported = false;
        }
        if (v >= 7000 && v <= 9250) {
            extTexture3dSupported = false;
        }
        GlModel::arbVboSupported = arbVboSupported;
    }
    if (arbVboSupported) {
        try {
            jvm::JArray<int> temp(1);
            gl->glGenBuffers(1, temp, 0);
        } catch (const jvm::Throwable&) {
            return -4;
        }
    }
    return 0;
}

void GlRenderer::clearDepthBuffer() {
    gl->glClear(256);
}

void GlRenderer::quit() {
    if (gl != nullptr) {
        try {
            MaterialManager::quit();
        } catch (const jvm::Throwable&) {
        }
    }
    // JAWTWindow.lockSurface/unlockSurface have nothing to lock here.
    if (window != nullptr) {
        if (context != nullptr) {
            GlCleaner::clear();
            try {
                if (jext::com_jogamp_opengl_GLContext::getCurrent() == context.get()) {
                    context->release();
                }
            } catch (const jvm::Throwable&) {
            }
            try {
                context->destroy();
            } catch (const jvm::Throwable&) {
            }
        }
    }
    if (drawable != nullptr) {
        try {
            drawable->setRealized(false);
        } catch (const jvm::Throwable&) {
        }
    }
    window = nullptr;
    gl = nullptr;
    context = nullptr;
    drawable = nullptr;
    LightingManager::destroy();
    enabled = false;
}

void GlRenderer::translateTextureMatrix(float x, float y, float z) {
    gl->glMatrixMode(5890);
    if (textureMatrixModified) {
        gl->glLoadIdentity();
    }
    gl->glTranslatef(x, y, z);
    gl->glMatrixMode(5888);
    textureMatrixModified = true;
}

void GlRenderer::setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitchRotation, float yawRotation, int scaleX, int scaleY) {
    int screenLeft = jvm::idiv(((x - centerX) << 8), scaleX);
    int screenRight = jvm::idiv(((x + width - centerX) << 8), scaleX);
    int screenTop = jvm::idiv(((y - centerY) << 8), scaleY);
    int screenBottom = jvm::idiv(((y + height - centerY) << 8), scaleY);
    gl->glMatrixMode(5889);
    gl->glLoadIdentity();
    setPerspectiveFrustum((float)screenLeft * NEAR_PLANE_SCALE, (float)screenRight * NEAR_PLANE_SCALE, (float)(-screenBottom) * NEAR_PLANE_SCALE, (float)(-screenTop) * NEAR_PLANE_SCALE, 50.0f, (float)GlobalConfig::VIEW_DISTANCE);
    setViewportBounds(x, canvasHeight - y - height, width, height);
    gl->glMatrixMode(5888);
    gl->glLoadIdentity();
    gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    if (pitchRotation != 0.0f) {
        gl->glRotatef(pitchRotation, 1.0f, 0.0f, 0.0f);
    }
    if (yawRotation != 0.0f) {
        gl->glRotatef(yawRotation, 0.0f, 1.0f, 0.0f);
    }
    orthographicActive = false;
    Rasteriser::screenLowerX = screenLeft;
    Rasteriser::screenUpperX = screenRight;
    Rasteriser::screenLowerY = screenTop;
    Rasteriser::screenUpperY = screenBottom;
}

void GlRenderer::setNormalArrayEnabled(bool enabled) {
    if (enabled == normalArrayEnabled) {
        return;
    }
    if (enabled) {
        gl->glEnableClientState(32885);
    } else {
        gl->glDisableClientState(32885);
    }
    normalArrayEnabled = enabled;
}

void GlRenderer::restoreLighting() {
    if (Preferences::highDetailLighting) {
        setLightingEnabled(true);
        setNormalArrayEnabled(true);
    } else {
        setLightingEnabled(false);
        setNormalArrayEnabled(false);
    }
}

void GlRenderer::setTextureCombineAlphaMode(int mode) {
    if (mode == textureCombineAlphaMode) {
        return;
    }
    if (mode == 0) {
        gl->glTexEnvi(8960, 34162, 8448);
    }
    if (mode == 1) {
        gl->glTexEnvi(8960, 34162, 7681);
    }
    if (mode == 2) {
        gl->glTexEnvi(8960, 34162, 260);
    }
    textureCombineAlphaMode = mode;
}

void GlRenderer::setPerspectiveFrustum(float xMin, float xMax, float yMin, float yMax, float nearClip, float farClip) {
    float width = xMax - xMin;
    float height = yMax - yMin;
    hFOV = 2 * (float)std::atan((double)(width / (2 * nearClip)));
    vFOV = 2 * (float)std::atan((double)(height / (2 * nearClip)));
    hFOV = (float)((double)hFOV * 57.29577951308232);
    vFOV = (float)((double)vFOV * 57.29577951308232);
    float nearClip2 = nearClip * 2.0f;
    matrix[0] = nearClip2 / (xMax - xMin);
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;
    matrix[4] = 0.0f;
    matrix[5] = nearClip2 / (yMax - yMin);
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;
    matrix[8] = (xMax + xMin) / (xMax - xMin);
    matrix[9] = (yMax + yMin) / (yMax - yMin);
    matrix[10] = projectionZScale = -(farClip + nearClip) / (farClip - nearClip);
    matrix[11] = -1.0f;
    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = projectionZOffset = -(nearClip2 * farClip) / (farClip - nearClip);
    matrix[15] = 0.0f;
    gl->glLoadMatrixf(matrix, 0);
    projectionDistance = 0.0f;
    depthBias = 0.0f;
}

void GlRenderer::clearColorAndDepthBuffers(int rgb) {
    gl->glClearColor((float)((rgb >> 16) & 0xFF) / 255.0f, (float)((rgb >> 8) & 0xFF) / 255.0f, (float)(rgb & 0xFF) / 255.0f, 0.0f);
    gl->glClear(256 | 16384);
    gl->glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
}

void GlRenderer::setTextureId(int id) {
    if (id == textureId) {
        return;
    }
    if (id == -1) {
        gl->glDisable(3553);
    } else {
        if (textureId == -1) {
            gl->glEnable(3553);
        }
        gl->glBindTexture(3553, id);
    }
    textureId = id;
}

void GlRenderer::disableDepthMask() {
    gl->glDepthMask(false);
}

float GlRenderer::getProjectionDistance() {
    return projectionDistance;
}

int GlRenderer::init(jvm::Ref<jext::java_awt_Canvas> canvas, int numSamples) {
    // JOGL's GLProfile(GL3bc)/GLCapabilities/AWTGraphicsConfiguration/NewtFactoryAWT/drawable factory
    // chain is GLDrawable::create (platform/jogl.h); the JAWTWindow has no surface lock to take, so
    // window is only a marker that a drawable exists.
    try {
        if (!canvas->isDisplayable()) {
            return -1;
        }
        window = jnew<jext::com_jogamp_nativewindow_awt_JAWTWindow>();
        drawable = jext::com_jogamp_opengl_GLDrawable::create(canvas, numSamples > 0 ? numSamples * 4 : 0);
        drawable->setRealized(true);
        int swapBuffersAttempts = 0;
        int result;
        while (true) {
            context = drawable->createContext(nullptr);
            try {
                result = context->makeCurrent();
                if (result != 0) {
                    break;
                }
            } catch (const jvm::Exception&) {
            }
            if (swapBuffersAttempts++ > 5) {
                return -2;
            }
            ThreadUtils::sleep(1000LL);
        }
        gl = jext::com_jogamp_opengl_GLContext::getCurrentGL();
        gl->glLineWidth((float)GameShell::canvasScale);
        enabled = true;
        canvasWidth = canvas->getSize()->width;
        canvasHeight = canvas->getSize()->height;
        result = checkContext();
        if (result != 0) {
            quit();
            return result;
        }
        initDefaultTexture();
        initGlState();
        gl->glClear(16384);
        swapBuffersAttempts = 0;
        while (true) {
            try {
                drawable->swapBuffers();
                break;
            } catch (const jvm::Exception&) {
                if (swapBuffersAttempts++ > 5) {
                    quit();
                    return -3;
                }
                ThreadUtils::sleep(100LL);
            }
        }
        gl->glClear(16384);
        return 0;
    } catch (const jvm::Throwable&) {
        quit();
        return -5;
    }
}

void GlRenderer::setCanvasSize(int width, int height) {
    canvasWidth = width;
    canvasHeight = height;
    orthographicActive = false;
    if (gl != nullptr) {
        gl->glLineWidth((float)GameShell::canvasScale);  // not in Java: it can change
    }
}

void GlRenderer::setViewportBounds(int x, int y, int width, int height) {
    leftMargin = x;
    topMargin = y;
    viewportWidth = width;
    viewportHeight = height;
    resizeViewport();
}

void GlRenderer::antiAliasViewport() {
    // resizeViewport's rectangle
    platform::Smaa::apply(gl, GameShell::windowX(leftMargin), GameShell::windowY(topMargin), GameShell::windowWidth(leftMargin, viewportWidth), GameShell::windowHeight(topMargin, viewportHeight));
}

void GlRenderer::resizeViewport() {
    gl->glViewport(GameShell::windowX(leftMargin), GameShell::windowY(topMargin), GameShell::windowWidth(leftMargin, viewportWidth), GameShell::windowHeight(topMargin, viewportHeight));
}

void GlRenderer::setupModelPreview(int centerX, int centerY, int zoom, int depthOffset, int scaleX, int scaleY) {
    int left = -centerX;
    int right = canvasWidth - centerX;
    int top = -centerY;
    int bottom = canvasHeight - centerY;
    gl->glMatrixMode(5889);
    gl->glLoadIdentity();
    float scale = (float)zoom / 512.0f;
    float orthoScaleX = scale * (256.0f / (float)scaleX);
    float orthoScaleY = scale * (256.0f / (float)scaleY);
    gl->glOrtho((double)((float)left * orthoScaleX), (double)((float)right * orthoScaleX), (double)((float)(-bottom) * orthoScaleY), (double)((float)(-top) * orthoScaleY), (double)(50 - depthOffset), (double)(GlobalConfig::VIEW_DISTANCE - depthOffset));
    setViewportBounds(0, 0, canvasWidth, canvasHeight);
    gl->glMatrixMode(5888);
    gl->glLoadIdentity();
    gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    orthographicActive = false;
}

void GlRenderer::setTextureCombineRgbMode(int mode) {
    if (mode == textureCombineRgbMode) {
        return;
    }
    if (mode == 0) {
        gl->glTexEnvi(8960, 34161, 8448);
    }
    if (mode == 1) {
        gl->glTexEnvi(8960, 34161, 7681);
    }
    if (mode == 2) {
        gl->glTexEnvi(8960, 34161, 260);
    }
    if (mode == 3) {
        gl->glTexEnvi(8960, 34161, 34023);
    }
    if (mode == 4) {
        gl->glTexEnvi(8960, 34161, 34164);
    }
    if (mode == 5) {
        gl->glTexEnvi(8960, 34161, 34165);
    }
    textureCombineRgbMode = mode;
}

void GlRenderer::initDefaultTexture() {
    jvm::JArray<int> texId = jvm::JArray<int>(1);
    gl->glGenTextures(1, texId, 0);
    defaultTextureId = texId[0];
    gl->glBindTexture(3553, defaultTextureId);
    gl->glTexImage2D(3553, 0, 4, 1, 1, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_IntBuffer::wrap(jvm::JArray<int>{-1})));
    LightingManager::allocateLightArrays();
    MaterialManager::init();
}

void GlRenderer::resetMaterial() {
    MaterialManager::setMaterial(0, 0);
}

// static initializers, in Java's textual order
void GlRenderer::clinit() {
    matrix = jvm::JArray<float>(16);
    RADEON = JagString::parse(jvm::String("radeon"));
}

} // namespace rt4
