#include "graphics/GlRenderer.h"

#include <cmath>
#include <memory>
#include <string>

#include "client/GameShell.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Text.h"
#include "core/ThreadUtils.h"
#include "graphics/FogManager.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlModel.h"
#include "graphics/MaterialManager.h"
#include "graphics/Rasteriser.h"
#include "world/LightingManager.h"
#include "jvm/JavaExternals.h"
#include "platform/GlWindow.h"
#include "platform/OpenGL.h"
#include "platform/Smaa.h"

namespace rt4 {

float GlRenderer::vFOV = 0.0f;
float GlRenderer::hFOV = 0.0f;
float GlRenderer::projectionZScale;
int GlRenderer::maxTextureUnits;
float GlRenderer::projectionZOffset;
bool GlRenderer::extTexture3dSupported;
int GlRenderer::maxTextureImageUnits;
bool GlRenderer::arbMultisampleSupported;
int GlRenderer::defaultTextureId;
int GlRenderer::canvasHeight;
bool GlRenderer::arbVboSupported;
int GlRenderer::maxTextureCoords;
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
Array<float> GlRenderer::matrix = Array<float>(16);
bool GlRenderer::fogEnabled = true;
int GlRenderer::leftMargin;
int GlRenderer::topMargin;
int GlRenderer::viewportWidth;
int GlRenderer::viewportHeight;

namespace {
std::unique_ptr<platform::GlWindow> s_window;
}

GlRenderer::WindowArea GlRenderer::windowArea(int x, int y, int width, int height) {
    int left = 0, bottom = 0;
    if (s_window) s_window->getCanvasOrigin(left, bottom);
    return {left + GameShell::windowX(x), bottom + GameShell::windowY(y), GameShell::windowWidth(x, width), GameShell::windowHeight(y, height)};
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
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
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
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(matrix.data());
    glMatrixMode(GL_MODELVIEW);
}

void GlRenderer::swapBuffers() {
    if (!s_window) return;
    try {
        s_window->swapBuffers();
    } catch (const jvm::Exception&) {
    }
}

void GlRenderer::setFogEnabled(bool enabled) {
    if (enabled == fogEnabled) {
        return;
    }
    if (enabled) {
        glEnable(GL_FOG);
    } else {
        glDisable(GL_FOG);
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
    glDisable(GL_TEXTURE_2D);
    textureId = -1;
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    textureCombineRgbMode = 0;
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    textureCombineAlphaMode = 0;
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    lightingEnabled = true;
    depthTestEnabled = true;
    fogEnabled = true;
    resetMaterial();
    glActiveTexture(GL_TEXTURE1);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glActiveTexture(GL_TEXTURE0);
    platform::OpenGl::setSwapInterval(0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glShadeModel(GL_SMOOTH);
    glClearDepth(1.0);
    glDepthFunc(GL_LEQUAL);
    enableDepthMask();
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glPolygonMode(GL_FRONT, GL_FILL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.0f);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    normalArrayEnabled = true;
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    FogManager::setup();
    LightingManager::initGlLightParameters();
}

void GlRenderer::enableDepthMask() {
    glDepthMask(true);
}

void GlRenderer::setDepthTestEnabled(bool enabled) {
    if (enabled == depthTestEnabled) {
        return;
    }
    if (enabled) {
        glEnable(GL_DEPTH_TEST);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    depthTestEnabled = enabled;
}

void GlRenderer::setDepthLayer(float layer) {
    setDepthBias(3000.0f, layer * 1.5f);
}

void GlRenderer::draw() {
    GLint drawBuffer, readBuffer;
    glGetIntegerv(GL_DRAW_BUFFER, &drawBuffer);
    glGetIntegerv(GL_READ_BUFFER, &readBuffer);
    glDrawBuffer(GL_BACK_LEFT);
    glReadBuffer(GL_FRONT_LEFT);
    setTextureId(-1);
    glPushAttrib(GL_ENABLE_BIT);
    glDisable(GL_FOG);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_ALPHA_TEST);
    glRasterPos2i(0, 0);
    const WindowArea canvas = windowArea(0, 0, canvasWidth, canvasHeight);
    glCopyPixels(canvas.x, canvas.y, GameShell::windowX(canvasWidth), GameShell::windowY(canvasHeight), GL_COLOR);
    glPopAttrib();
    glDrawBuffer(drawBuffer);
    glReadBuffer(readBuffer);
}

void GlRenderer::createAndDestroyContext(Ref<jext::java_awt_Canvas> canvas) {
    if (!canvas->isDisplayable()) return;
    try {
        platform::GlWindow(canvas, -1).makeCurrent();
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
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho((double)0, (double)canvasWidth, (double)0, (double)canvasHeight, -1.0, 1.0);
    setViewportBounds(0, 0, canvasWidth, canvasHeight);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    orthographicActive = true;
}

void GlRenderer::setLightingEnabled(bool enabled) {
    if (enabled == lightingEnabled) {
        return;
    }
    if (enabled) {
        glEnable(GL_LIGHTING);
    } else {
        glDisable(GL_LIGHTING);
    }
    lightingEnabled = enabled;
}

float GlRenderer::getDepthBias() {
    return depthBias;
}

int GlRenderer::checkContext() {
    int result = 0;
    const std::string vendor = jvm::toLowerCase(platform::OpenGl::describe(GL_VENDOR));
    // Windows' own, and one that draws without the graphics card
    for (const char* slow : {"microsoft", "brian paul", "mesa"})
        if (vendor.find(slow) != std::string::npos) result |= 0x1;
    const int version = platform::OpenGl::version();
    if (version == 0) result |= 0x4;
    if (version < 12) result |= 0x2;
    if (!platform::OpenGl::hasExtension("GL_ARB_multitexture")) {
        result |= 0x8;
    }
    if (!platform::OpenGl::hasExtension("GL_ARB_texture_env_combine")) {
        result |= 0x20;
    }
    glGetIntegerv(GL_MAX_TEXTURE_UNITS, &maxTextureUnits);
    glGetIntegerv(GL_MAX_TEXTURE_COORDS, &maxTextureCoords);
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxTextureImageUnits);
    if (maxTextureUnits < 2 || maxTextureCoords < 2 || maxTextureImageUnits < 2) {
        result |= 0x10;
    }
    if (result != 0) {
        return result;
    }
    arbVboSupported = platform::OpenGl::hasExtension("GL_ARB_vertex_buffer_object");
    arbMultisampleSupported = platform::OpenGl::hasExtension("GL_ARB_multisample");
    arbTextureCubeMapSupported = platform::OpenGl::hasExtension("GL_ARB_texture_cube_map");
    arbVertexProgramSupported = platform::OpenGl::hasExtension("GL_ARB_vertex_program");
    extTexture3dSupported = platform::OpenGl::hasExtension("GL_EXT_texture3D");
    const Text renderer = Text(platform::OpenGl::describe(GL_RENDERER).c_str()).toLowerCase();
    if (renderer.indexOf("radeon") != -1) {
        int v = 0;
        Array<Text> rendererParts = renderer.replaceAll("/", " ").split(32);
        for (int i = 0; i < rendererParts.length(); i++) {
            Text part = rendererParts[i];
            if (part.length() >= 4 && part.substring(0, 4).isNumber()) {
                v = part.substring(0, 4).toNumber();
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
    return 0;
}

void GlRenderer::clearDepthBuffer() {
    glClear(GL_DEPTH_BUFFER_BIT);
}

void GlRenderer::quit() {
    if (platform::OpenGl::isLoaded()) {
        try {
            MaterialManager::quit();
        } catch (const jvm::Throwable&) {
        }
    }
    if (s_window) {
        GlCleaner::clear();
        s_window.reset();
    }
    LightingManager::destroy();
    enabled = false;
}

void GlRenderer::translateTextureMatrix(float x, float y, float z) {
    glMatrixMode(GL_TEXTURE);
    if (textureMatrixModified) {
        glLoadIdentity();
    }
    glTranslatef(x, y, z);
    glMatrixMode(GL_MODELVIEW);
    textureMatrixModified = true;
}

void GlRenderer::setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitchRotation, float yawRotation, int scaleX, int scaleY) {
    int screenLeft = divide((x - centerX) << 8, scaleX);
    int screenRight = divide((x + width - centerX) << 8, scaleX);
    int screenTop = divide((y - centerY) << 8, scaleY);
    int screenBottom = divide((y + height - centerY) << 8, scaleY);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    setPerspectiveFrustum((float)screenLeft * NEAR_PLANE_SCALE, (float)screenRight * NEAR_PLANE_SCALE, (float)(-screenBottom) * NEAR_PLANE_SCALE, (float)(-screenTop) * NEAR_PLANE_SCALE, 50.0f, (float)GlobalConfig::VIEW_DISTANCE);
    setViewportBounds(x, canvasHeight - y - height, width, height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    if (pitchRotation != 0.0f) {
        glRotatef(pitchRotation, 1.0f, 0.0f, 0.0f);
    }
    if (yawRotation != 0.0f) {
        glRotatef(yawRotation, 0.0f, 1.0f, 0.0f);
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
        glEnableClientState(GL_NORMAL_ARRAY);
    } else {
        glDisableClientState(GL_NORMAL_ARRAY);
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
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    }
    if (mode == 1) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
    }
    if (mode == 2) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_ADD);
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
    glLoadMatrixf(matrix.data());
    projectionDistance = 0.0f;
    depthBias = 0.0f;
}

void GlRenderer::clearColorAndDepthBuffers(int rgb) {
    glClearColor((float)((rgb >> 16) & 0xFF) / 255.0f, (float)((rgb >> 8) & 0xFF) / 255.0f, (float)(rgb & 0xFF) / 255.0f, 0.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
}

void GlRenderer::setTextureId(int id) {
    if (id == textureId) {
        return;
    }
    if (id == -1) {
        glDisable(GL_TEXTURE_2D);
    } else {
        if (textureId == -1) {
            glEnable(GL_TEXTURE_2D);
        }
        glBindTexture(GL_TEXTURE_2D, id);
    }
    textureId = id;
}

void GlRenderer::disableDepthMask() {
    glDepthMask(false);
}

float GlRenderer::getProjectionDistance() {
    return projectionDistance;
}

int GlRenderer::init(Ref<jext::java_awt_Canvas> canvas, int numSamples) {
    try {
        if (!canvas->isDisplayable()) {
            return -1;
        }
        s_window.reset();
        s_window.reset(new platform::GlWindow(canvas, numSamples > 0 ? numSamples * 4 : 0));
        for (int attempt = 0; !s_window->makeCurrent(); attempt++) {
            if (attempt > 5) {
                return -2;
            }
            ThreadUtils::sleep(1000LL);
        }
        glLineWidth((float)GameShell::canvasScale);
        enabled = true;
        canvasWidth = canvas->getSize()->width;
        canvasHeight = canvas->getSize()->height;
        const int result = checkContext();
        if (result != 0) {
            quit();
            return result;
        }
        initDefaultTexture();
        initGlState();
        glClear(GL_COLOR_BUFFER_BIT);
        s_window->swapBuffers();
        glClear(GL_COLOR_BUFFER_BIT);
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
    if (platform::OpenGl::isLoaded()) {
        glLineWidth((float)GameShell::canvasScale);  // not in Java: it can change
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
    const WindowArea area = windowArea(leftMargin, topMargin, viewportWidth, viewportHeight);
    platform::Smaa::apply(area.x, area.y, area.width, area.height);
}

void GlRenderer::resizeViewport() {
    const WindowArea area = windowArea(leftMargin, topMargin, viewportWidth, viewportHeight);
    glViewport(area.x, area.y, area.width, area.height);
}

void GlRenderer::setupModelPreview(int centerX, int centerY, int zoom, int depthOffset, int scaleX, int scaleY) {
    int left = -centerX;
    int right = canvasWidth - centerX;
    int top = -centerY;
    int bottom = canvasHeight - centerY;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float scale = (float)zoom / 512.0f;
    float orthoScaleX = scale * (256.0f / (float)scaleX);
    float orthoScaleY = scale * (256.0f / (float)scaleY);
    glOrtho((double)((float)left * orthoScaleX), (double)((float)right * orthoScaleX), (double)((float)(-bottom) * orthoScaleY), (double)((float)(-top) * orthoScaleY), (double)(50 - depthOffset), (double)(GlobalConfig::VIEW_DISTANCE - depthOffset));
    setViewportBounds(0, 0, canvasWidth, canvasHeight);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    orthographicActive = false;
}

void GlRenderer::setTextureCombineRgbMode(int mode) {
    if (mode == textureCombineRgbMode) {
        return;
    }
    if (mode == 0) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    }
    if (mode == 1) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    }
    if (mode == 2) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD);
    }
    if (mode == 3) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_SUBTRACT);
    }
    if (mode == 4) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD_SIGNED);
    }
    if (mode == 5) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
    }
    textureCombineRgbMode = mode;
}

void GlRenderer::initDefaultTexture() {
    defaultTextureId = platform::OpenGl::newTexture();
    const uint32_t white = 0xFFFFFFFF;
    glBindTexture(GL_TEXTURE_2D, defaultTextureId);
    glTexImage2D(GL_TEXTURE_2D, 0, 4, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    LightingManager::allocateLightArrays();
    MaterialManager::init();
}

void GlRenderer::resetMaterial() {
    MaterialManager::setMaterial(0, 0);
}

} // namespace rt4
