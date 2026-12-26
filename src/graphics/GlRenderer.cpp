#include "graphics/GlRenderer.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <string>

#include "client/GameShell.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/ThreadUtils.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlModel.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "jvm/JavaExternals.h"
#include "platform/GlWindow.h"
#include "platform/Smaa.h"
#include "world/Lights.h"

namespace rt4 {

bool GlRenderer::enabled = false;
int GlRenderer::canvasWidth;
int GlRenderer::canvasHeight;
int GlRenderer::maxTextureUnits;
bool GlRenderer::arbVboSupported;
bool GlRenderer::arbMultisampleSupported;
bool GlRenderer::arbTextureCubeMapSupported;
bool GlRenderer::arbVertexProgramSupported;
bool GlRenderer::extTexture3dSupported;
int GlRenderer::defaultTextureId;
int GlRenderer::animationClock = 0;

bool GlRenderer::lighting_ = true;
bool GlRenderer::fog_ = true;
bool GlRenderer::depthTest_ = true;
bool GlRenderer::normalArray_ = true;
bool GlRenderer::textureMoved_ = false;
bool GlRenderer::flat_ = false;  // a 2D view
int GlRenderer::textureId_ = -1;
GLenum GlRenderer::colorCombine_ = GL_MODULATE;
GLenum GlRenderer::alphaCombine_ = GL_MODULATE;
GlRenderer::WindowArea GlRenderer::viewport_;
float GlRenderer::biasDistance_ = 0.0f;
float GlRenderer::depthBias_ = 0.0f;

namespace {

std::unique_ptr<platform::GlWindow> s_window;

float s_projection[16];
// Its values for the depth without a bias
float s_depthScale, s_depthOffset;

// The scene's sides are at these places, at this distance.
const float NEAREST = 50.0f;
const float NEAREST_SCALE = 0.09765625f;  // NEAREST / 512

void setProjection() {
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(s_projection);
    glMatrixMode(GL_MODELVIEW);
}

void setPerspective(float left, float right, float bottom, float top, float nearest, float farthest) {
    const float width = right - left, height = top - bottom;
    std::fill(s_projection, s_projection + 16, 0.0f);
    s_projection[0] = nearest * 2.0f / width;
    s_projection[5] = nearest * 2.0f / height;
    s_projection[8] = (right + left) / width;
    s_projection[9] = (top + bottom) / height;
    s_projection[10] = s_depthScale = -(farthest + nearest) / (farthest - nearest);
    s_projection[11] = -1.0f;
    s_projection[14] = s_depthOffset = -(nearest * 2.0f * farthest) / (farthest - nearest);
    setProjection();
}

} // namespace

// ---- the window ----------------------------------------------------------------------------

void GlRenderer::init(const Ref<jext::java_awt_Canvas>& canvas, int samples) {
    try {
        if (!canvas->isDisplayable()) return;
        s_window.reset();
        s_window.reset(new platform::GlWindow(canvas, samples > 0 ? samples * 4 : 0));
        for (int attempt = 0; !s_window->makeCurrent(); attempt++) {
            if (attempt > 5) return;
            ThreadUtils::sleep(1000);
        }
        glLineWidth((float)GameShell::canvasScale);
        enabled = true;
        canvasWidth = canvas->getSize()->width;
        canvasHeight = canvas->getSize()->height;
        if (!checkContext()) {
            quit();
            return;
        }
        createTextures();
        initState();
        glClear(GL_COLOR_BUFFER_BIT);
        s_window->swapBuffers();
        glClear(GL_COLOR_BUFFER_BIT);
    } catch (const jvm::Throwable&) {
        quit();
    }
}

void GlRenderer::tryContext(const Ref<jext::java_awt_Canvas>& canvas) {
    if (!canvas->isDisplayable()) return;
    try {
        platform::GlWindow(canvas, -1).makeCurrent();
    } catch (const jvm::Throwable&) {
    }
}

bool GlRenderer::checkContext() {
    using platform::OpenGl;
    const auto describe = [](GLenum what) {
        std::string text = OpenGl::describe(what);
        for (char& c : text) c = (char)std::tolower((unsigned char)c);
        return text;
    };
    const std::string vendor = describe(GL_VENDOR);
    // Windows' own, and one that draws without the graphics card
    for (const char* slow : {"microsoft", "brian paul", "mesa"})
        if (vendor.find(slow) != std::string::npos) return false;
    if (OpenGl::version() < 12) return false;
    if (!OpenGl::hasExtension("GL_ARB_multitexture") || !OpenGl::hasExtension("GL_ARB_texture_env_combine")) return false;
    int coordinates, images;
    glGetIntegerv(GL_MAX_TEXTURE_UNITS, &maxTextureUnits);
    glGetIntegerv(GL_MAX_TEXTURE_COORDS, &coordinates);
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &images);
    if (maxTextureUnits < 2 || coordinates < 2 || images < 2) return false;

    arbVboSupported = OpenGl::hasExtension("GL_ARB_vertex_buffer_object");
    arbMultisampleSupported = OpenGl::hasExtension("GL_ARB_multisample");
    arbTextureCubeMapSupported = OpenGl::hasExtension("GL_ARB_texture_cube_map");
    arbVertexProgramSupported = OpenGl::hasExtension("GL_ARB_vertex_program");
    extTexture3dSupported = OpenGl::hasExtension("GL_EXT_texture3D");
    const std::string renderer = describe(GL_RENDERER);
    if (renderer.find("radeon") != std::string::npos) {
        // The first word that begins with four digits is the model. Old ones say they can do more than they can.
        int model = 0;
        for (size_t at = 0; at < renderer.size() && model == 0;) {
            const size_t end = std::min(renderer.find_first_of(" /", at), renderer.size());
            const std::string word = renderer.substr(at, 4);
            if (end - at >= 4 && word.find_first_not_of("0123456789") == std::string::npos) model = std::atoi(word.c_str());
            at = end + 1;
        }
        if (model >= 7000 && model <= 7999) arbVboSupported = false;
        if (model >= 7000 && model <= 9250) extTexture3dSupported = false;
        GlModel::streamsFromCard = arbVboSupported;  // on others it stays false, as in Java
    }
    return true;
}

void GlRenderer::createTextures() {
    defaultTextureId = platform::OpenGl::newTexture();
    const uint32_t white = 0xFFFFFFFF;
    glBindTexture(GL_TEXTURE_2D, defaultTextureId);
    glTexImage2D(GL_TEXTURE_2D, 0, 4, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    Materials::load();
}

void GlRenderer::initState() {
    flat_ = false;
    glDisable(GL_TEXTURE_2D);
    textureId_ = -1;
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    lighting_ = depthTest_ = fog_ = true;
    Materials::clear();
    for (GLenum unit : {GL_TEXTURE1, GL_TEXTURE0}) {
        glActiveTexture(unit);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    }
    colorCombine_ = alphaCombine_ = GL_MODULATE;
    platform::OpenGl::setSwapInterval(0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glShadeModel(GL_SMOOTH);
    glClearDepth(1.0);
    glDepthFunc(GL_LEQUAL);
    enableDepthMask();
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    textureMoved_ = false;
    glPolygonMode(GL_FRONT, GL_FILL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.0f);
    for (GLenum array : {GL_VERTEX_ARRAY, GL_NORMAL_ARRAY, GL_COLOR_ARRAY, GL_TEXTURE_COORD_ARRAY}) glEnableClientState(array);
    normalArray_ = true;
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    // Nothing is drawn as points, but on some cards this changes the rounding of the water's colours.
    if (platform::OpenGl::hasExtension("GL_ARB_point_parameters")) {
        const float smallerFarAway[] = {1.0f, 0.0f, 5.0E-4f};
        glPointParameterfv(GL_POINT_DISTANCE_ATTENUATION, smallerFarAway);
        float largest = 0.0f;
        glGetFloatv(GL_POINT_SIZE_MAX, &largest);
        glPointParameterf(GL_POINT_SIZE_MIN, 1.0f);
        glPointParameterf(GL_POINT_SIZE_MAX, std::min(largest, 1024.0f));
    }
    Atmosphere::setup();
    Lights::setup();
}

void GlRenderer::quit() {
    Materials::unload();
    if (s_window) {
        GlCleaner::clear();
        s_window.reset();
    }
    Lights::clear();
    enabled = false;
}

void GlRenderer::setCanvasSize(int width, int height) {
    canvasWidth = width;
    canvasHeight = height;
    flat_ = false;
    if (platform::OpenGl::isLoaded()) glLineWidth((float)GameShell::canvasScale);  // not in Java: it can change
}

GlRenderer::WindowArea GlRenderer::windowArea(int x, int y, int width, int height) {
    int left = 0, bottom = 0;
    if (s_window) s_window->getCanvasOrigin(left, bottom);
    return {left + GameShell::windowX(x), bottom + GameShell::windowY(y), GameShell::windowWidth(x, width), GameShell::windowHeight(y, height)};
}

void GlRenderer::swapBuffers() {
    if (!s_window) return;
    try {
        s_window->swapBuffers();
    } catch (const jvm::Exception&) {  // the window is gone
    }
}

void GlRenderer::copyFrontToBack() {
    GLint drawBuffer, readBuffer;
    glGetIntegerv(GL_DRAW_BUFFER, &drawBuffer);
    glGetIntegerv(GL_READ_BUFFER, &readBuffer);
    glDrawBuffer(GL_BACK_LEFT);
    glReadBuffer(GL_FRONT_LEFT);
    setTextureId(-1);
    glPushAttrib(GL_ENABLE_BIT);
    for (GLenum capability : {GL_FOG, GL_BLEND, GL_DEPTH_TEST, GL_ALPHA_TEST}) glDisable(capability);
    glRasterPos2i(0, 0);
    const WindowArea canvas = windowArea(0, 0, canvasWidth, canvasHeight);
    glCopyPixels(canvas.x, canvas.y, GameShell::windowX(canvasWidth), GameShell::windowY(canvasHeight), GL_COLOR);
    glPopAttrib();
    glDrawBuffer(drawBuffer);
    glReadBuffer(readBuffer);
}

void GlRenderer::clearColorAndDepthBuffers(int rgb) {
    glClearColor((float)((rgb >> 16) & 0xFF) / 255.0f, (float)((rgb >> 8) & 0xFF) / 255.0f, (float)(rgb & 0xFF) / 255.0f, 0.0f);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
}

void GlRenderer::clearDepthBuffer() { glClear(GL_DEPTH_BUFFER_BIT); }

void GlRenderer::antiAliasViewport() {
    const WindowArea area = windowArea(viewport_.x, viewport_.y, viewport_.width, viewport_.height);
    platform::Smaa::apply(area.x, area.y, area.width, area.height);
}

// ---- views ---------------------------------------------------------------------------------

void GlRenderer::setViewport(int x, int y, int width, int height) {
    viewport_ = {x, y, width, height};
    const WindowArea area = windowArea(x, y, width, height);
    glViewport(area.x, area.y, area.width, area.height);
}

void GlRenderer::begin2D() {
    Materials::clear();
    if (!flat_) {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, (double)canvasWidth, 0.0, (double)canvasHeight, -1.0, 1.0);
        setViewport(0, 0, canvasWidth, canvasHeight);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        flat_ = true;
    }
    setLightingEnabled(false);
    setDepthTestEnabled(false);
    setFogEnabled(false);
    resetTextureMatrix();
}

void GlRenderer::begin2DReplace() {
    begin2D();
    setColorCombine(GL_REPLACE);
    setAlphaCombine(GL_REPLACE);
}

void GlRenderer::begin2DModulate() {
    begin2D();
    setColorCombine(GL_MODULATE);
    setAlphaCombine(GL_MODULATE);
}

void GlRenderer::begin2DNoTexture() {
    begin2D();
    setTextureId(-1);
}

void GlRenderer::setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitch, float yaw, int scaleX, int scaleY) {
    const int left = divide((x - centerX) << 8, scaleX), right = divide((x + width - centerX) << 8, scaleX);
    const int top = divide((y - centerY) << 8, scaleY), bottom = divide((y + height - centerY) << 8, scaleY);
    setPerspective((float)left * NEAREST_SCALE, (float)right * NEAREST_SCALE, (float)-bottom * NEAREST_SCALE, (float)-top * NEAREST_SCALE, NEAREST, (float)GlobalConfig::VIEW_DISTANCE);
    biasDistance_ = depthBias_ = 0.0f;
    setViewport(x, canvasHeight - y - height, width, height);
    glLoadIdentity();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    if (pitch != 0.0f) glRotatef(pitch, 1.0f, 0.0f, 0.0f);
    if (yaw != 0.0f) glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    flat_ = false;
    Rasteriser::screenLowerX = left;
    Rasteriser::screenUpperX = right;
    Rasteriser::screenLowerY = top;
    Rasteriser::screenUpperY = bottom;
}

void GlRenderer::setFullscreenCamera(int centerX, int centerY, int scaleX, int scaleY) {
    setupPerspectiveView(0, 0, canvasWidth, canvasHeight, centerX, centerY, 0.0f, 0.0f, scaleX, scaleY);
}

void GlRenderer::setupModelPreview(int centerX, int centerY, int zoom, int depthOffset, int scaleX, int scaleY) {
    const float scale = (float)zoom / 512.0f;
    const float scaledX = scale * (256.0f / (float)scaleX), scaledY = scale * (256.0f / (float)scaleY);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho((double)((float)-centerX * scaledX), (double)((float)(canvasWidth - centerX) * scaledX),
            (double)((float)(centerY - canvasHeight) * scaledY), (double)((float)centerY * scaledY),
            (double)(50 - depthOffset), (double)(GlobalConfig::VIEW_DISTANCE - depthOffset));
    setViewport(0, 0, canvasWidth, canvasHeight);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    flat_ = false;
}

void GlRenderer::setDepthBias(float distance, float bias) {
    if (flat_ || (distance == biasDistance_ && bias == depthBias_)) return;
    biasDistance_ = distance;
    depthBias_ = bias;
    s_projection[10] = s_depthScale;
    s_projection[14] = s_depthOffset;
    if (bias != 0.0f) {
        const float scale = distance / (bias + distance);
        s_projection[10] += -s_depthOffset * (1.0f - scale) * (1.0f - scale) / bias;
        s_projection[14] = s_depthOffset * (scale * scale);
    }
    setProjection();
}

void GlRenderer::setDepthLayer(float layer) { setDepthBias(3000.0f, layer * 1.5f); }

// ---- state ---------------------------------------------------------------------------------

void GlRenderer::setCapability(GLenum capability, bool& now, bool enabled) {
    if (now == enabled) return;
    now = enabled;
    if (enabled) glEnable(capability);
    else glDisable(capability);
}

void GlRenderer::setLightingEnabled(bool enabled) { setCapability(GL_LIGHTING, lighting_, enabled); }
void GlRenderer::setFogEnabled(bool enabled) { setCapability(GL_FOG, fog_, enabled); }
void GlRenderer::setDepthTestEnabled(bool enabled) { setCapability(GL_DEPTH_TEST, depthTest_, enabled); }

void GlRenderer::setNormalArrayEnabled(bool enabled) {
    if (normalArray_ == enabled) return;
    normalArray_ = enabled;
    if (enabled) glEnableClientState(GL_NORMAL_ARRAY);
    else glDisableClientState(GL_NORMAL_ARRAY);
}

void GlRenderer::restoreLighting() {
    setLightingEnabled(Preferences::highDetailLighting);
    setNormalArrayEnabled(Preferences::highDetailLighting);
}

void GlRenderer::setTextureId(int id) {
    if (id == textureId_) return;
    if (id == -1) {
        glDisable(GL_TEXTURE_2D);
    } else {
        if (textureId_ == -1) glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, id);
    }
    textureId_ = id;
}

void GlRenderer::setColorCombine(GLenum mode) {
    if (mode == colorCombine_) return;
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, mode);
    colorCombine_ = mode;
}

void GlRenderer::setAlphaCombine(GLenum mode) {
    if (mode == alphaCombine_) return;
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, mode);
    alphaCombine_ = mode;
}

void GlRenderer::translateTextureMatrix(float x, float y, float z) {
    glMatrixMode(GL_TEXTURE);
    if (textureMoved_) glLoadIdentity();
    glTranslatef(x, y, z);
    glMatrixMode(GL_MODELVIEW);
    textureMoved_ = true;
}

void GlRenderer::resetTextureMatrix() {
    if (!textureMoved_) return;
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    textureMoved_ = false;
}

} // namespace rt4
