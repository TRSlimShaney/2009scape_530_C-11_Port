#include "graphics/GlRenderer.h"

#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>

#include "client/GameShell.h"
#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Errors.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlModel.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "platform/GlWindow.h"
#include "platform/Platform.h"
#include "platform/Smaa.h"
#include "graphics/GlSprite.h"
#include "world/Lights.h"

namespace rt4 {

namespace {

// The scene's sides are at these places, at this distance.
const float NEAREST = 50.0f;
const float NEAREST_SCALE = 0.09765625f;  // NEAREST / 512

} // namespace

struct GlRenderer::Hidden {
    std::unique_ptr<platform::GlWindow> window;
    float projection[16];
    // Its values for the depth without a bias
    float depthScale, depthOffset;
};

namespace {

typedef GlRenderer::Hidden Hidden;

void setProjection(Hidden& my) {
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(my.projection);
    glMatrixMode(GL_MODELVIEW);
}

void setPerspective(Hidden& my, float left, float right, float bottom, float top, float nearest, float farthest) {
    const float width = right - left, height = top - bottom;
    std::fill(my.projection, my.projection + 16, 0.0f);
    my.projection[0] = nearest * 2.0f / width;
    my.projection[5] = nearest * 2.0f / height;
    my.projection[8] = (right + left) / width;
    my.projection[9] = (top + bottom) / height;
    my.projection[10] = my.depthScale = -(farthest + nearest) / (farthest - nearest);
    my.projection[11] = -1.0f;
    my.projection[14] = my.depthOffset = -(nearest * 2.0f * farthest) / (farthest - nearest);
    setProjection(my);
}

} // namespace

GlRenderer::GlRenderer(Client& client) : client_(client), hidden(new Hidden()) {}
GlRenderer::~GlRenderer() = default;

// ---- the window ----------------------------------------------------------------------------

void GlRenderer::init(platform::Window& window, int samples) {
    Hidden& my = *hidden;
    try {
        my.window.reset();
        my.window.reset(new platform::GlWindow(window, samples));  // the original asked for four times as many as the setting says
        for (int attempt = 0; !my.window->makeCurrent(); attempt++) {
            if (attempt > 5) return;
            platform::sleep(1000);
        }
        glLineWidth((float)client_.canvasScale);
        enabled = true;
        canvasWidth = client_.canvasWidth;
        canvasHeight = client_.canvasHeight;
        if (!checkContext()) {
            quit();
            return;
        }
        createTextures();
        initState();
        glClear(GL_COLOR_BUFFER_BIT);
        my.window->swapBuffers();
        glClear(GL_COLOR_BUFFER_BIT);
    } catch (const std::exception&) {
        quit();
    }
}

void GlRenderer::tryContext(platform::Window& window) {
    try {
        platform::GlWindow(window, -1).makeCurrent();
    } catch (const std::exception&) {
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
    if (ConsoleProfile::isOn()) arbVertexProgramSupported = false;  // the Wii has none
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
        client_.gl.streamsFromCard = arbVboSupported;  // on others it stays false, as in the original
    }
    return true;
}

void GlRenderer::createTextures() {
    defaultTextureId = platform::OpenGl::newTexture();
    const uint32_t white = 0xFFFFFFFF;
    glBindTexture(GL_TEXTURE_2D, defaultTextureId);
    glTexImage2D(GL_TEXTURE_2D, 0, 4, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    client_.materials.load();
}

void GlRenderer::initState() {
    flat_ = false;
    glDisable(GL_TEXTURE_2D);
    textureId_ = -1;
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    lighting_ = depthTest_ = fog_ = true;
    client_.materials.clear();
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
    client_.atmosphere.setup();
    client_.lights.setup();
}

void GlRenderer::quit() {
    Hidden& my = *hidden;
    client_.materials.unload();
    if (my.window) {
        client_.glCleaner.clear();
        my.window.reset();
    }
    client_.lights.clear();
    enabled = false;
}

void GlRenderer::setCanvasSize(int width, int height) {
    canvasWidth = width;
    canvasHeight = height;
    flat_ = false;
    if (platform::OpenGl::isLoaded()) glLineWidth((float)client_.canvasScale);  // not in the original: it can change
}

GlRenderer::WindowArea GlRenderer::windowArea(int x, int y, int width, int height) {
    Hidden& my = *hidden;
    int left = 0, bottom = 0;
    if (my.window) my.window->getCanvasOrigin(left, bottom);
    return {left + client_.windowX(x), bottom + client_.windowY(y), client_.windowWidth(x, width), client_.windowHeight(y, height)};
}

void GlRenderer::swapBuffers() {
    Hidden& my = *hidden;
    if (!my.window) return;
    try {
        my.window->swapBuffers();
    } catch (const Error&) {  // the window is gone
    }
}

void GlRenderer::copyFrontToBack() {
    if (hidden->window && hidden->window->restorePicture()) return;  // what is shown was stretched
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
    glCopyPixels(canvas.x, canvas.y, client_.windowX(canvasWidth), client_.windowY(canvasHeight), GL_COLOR);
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
    client_.materials.clear();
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

void GlRenderer::setupPerspectiveView(int x, int y, int width, int height, int centerX, int centerY, float pitch, float yaw, int scaleX, int scaleY, int farthest) {
    Hidden& my = *hidden;
    const int left = divide((x - centerX) << 8, scaleX), right = divide((x + width - centerX) << 8, scaleX);
    const int top = divide((y - centerY) << 8, scaleY), bottom = divide((y + height - centerY) << 8, scaleY);
    setPerspective(my, (float)left * NEAREST_SCALE, (float)right * NEAREST_SCALE, (float)-bottom * NEAREST_SCALE, (float)-top * NEAREST_SCALE, NEAREST, (float)farthest);
    biasDistance_ = depthBias_ = 0.0f;
    setViewport(x, canvasHeight - y - height, width, height);
    glLoadIdentity();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    if (pitch != 0.0f) glRotatef(pitch, 1.0f, 0.0f, 0.0f);
    if (yaw != 0.0f) glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    flat_ = false;
    client_.rasteriser.screenLowerX = left;
    client_.rasteriser.screenUpperX = right;
    client_.rasteriser.screenLowerY = top;
    client_.rasteriser.screenUpperY = bottom;
}

void GlRenderer::setFullscreenCamera(int centerX, int centerY, int scaleX, int scaleY) {
    setupPerspectiveView(0, 0, canvasWidth, canvasHeight, centerX, centerY, 0.0f, 0.0f, scaleX, scaleY, GlobalConfig::VIEW_DISTANCE);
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
    Hidden& my = *hidden;
    if (flat_ || (distance == biasDistance_ && bias == depthBias_)) return;
    biasDistance_ = distance;
    depthBias_ = bias;
    my.projection[10] = my.depthScale;
    my.projection[14] = my.depthOffset;
    if (bias != 0.0f) {
        const float scale = distance / (bias + distance);
        my.projection[10] += -my.depthOffset * (1.0f - scale) * (1.0f - scale) / bias;
        my.projection[14] = my.depthOffset * (scale * scale);
    }
    setProjection(my);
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
    setLightingEnabled(client_.preferences.highDetailLighting);
    setNormalArrayEnabled(client_.preferences.highDetailLighting);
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
