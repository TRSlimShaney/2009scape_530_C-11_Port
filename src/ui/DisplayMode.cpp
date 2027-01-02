#include "ui/DisplayMode.h"

#include <algorithm>

#include "client/Client.h"
#include "client/GameShell.h"
#include "config/ConsoleProfile.h"
#include "config/Preferences.h"
#include "core/LocalizedText.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Textures.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareModel.h"
#include "graphics/SoftwareRaster.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/FullScreen.h"
#include "ui/InterfaceList.h"
#include "ui/LoadingBar.h"
#include "ui/MiniMenu.h"
#include "ui/InterfaceLayout.h"
#include "net/LoginManager.h"
#include "ui/ScreenAreas.h"
#include "world/SceneGraph.h"

namespace rt4 {

namespace {

void useFullScreen(Client& client, int newMode, int width, int height) {
    if (client.fullScreenWindow != nullptr && (newMode != DisplayMode::FULL_SCREEN || width != client.preferences.fullScreenWidth || height != client.preferences.fullScreenHeight))
        client.fullScreen.leave(client.fullScreenWindow);
    if (newMode != DisplayMode::FULL_SCREEN || client.fullScreenWindow != nullptr) return;
    client.fullScreenWindow = client.fullScreen.enter(width, height);
    if (client.fullScreenWindow == nullptr) return;
    client.preferences.fullScreenWidth = width;
    client.preferences.fullScreenHeight = height;
    client.preferences.write();
}

// The first time it takes a while: says so, with the software renderer
void tellLoading(Client& client) {
    client.scene.clear();
    client.raster.frameBuffer = FrameBuffer::create(client, client.canvasWidth, client.canvasHeight);
    client.raster.clear();
    if (client.state == Client::LOADING) LoadingBar::render(client, true, client.fonts.b12Full);
    else client.fonts.drawTextOnScreen(false, LocalizedText::of(Phrase::LOADING));
    client.raster.frameBuffer->show();
    client.paintFrameLetterbox();
}

void useHdResources(Client& client) {
    client.raster.frameBuffer = nullptr;
    client.rasteriser.sortsByQuicksort = true;
    client.rasteriser.textures->setCapacity(200);
    if (client.preferences.highDetailLighting) client.displayMode.useBrightness();
    client.miniMenu.clearSprites();
}

void useSdResources(Client& client) {
    client.raster.frameBuffer = FrameBuffer::create(client, 765, 503);
    client.rasteriser.sortsByQuicksort = false;
    client.rasteriser.textures->setCapacity(20);
    if (client.preferences.highDetailLighting) client.displayMode.useBrightness();
    client.miniMenu.clearSprites();
}

} // namespace

const float DisplayMode::EXPONENTS[4] = {0.9f, 0.8f, 0.7f, 0.6f};

void DisplayMode::useBrightness() {
    const int brightness = client_.preferences.brightness;
    if (client_.gl.enabled && client_.preferences.highDetailLighting) client_.rasteriser.setBrightness(0.7f);
    else if (brightness >= 1 && brightness <= 4) client_.rasteriser.setBrightness(EXPONENTS[brightness - 1]);
}

struct DisplayMode::Hidden {
    bool isResizable = false;
    bool wasHd = false;  // since the client started
};

namespace {

typedef DisplayMode::Hidden Hidden;

} // namespace

DisplayMode::DisplayMode(Client& client) : client_(client), hidden(new Hidden()) {}
DisplayMode::~DisplayMode() = default;

namespace {

// The login screen is HD's, which lies over a part of the world, or SD's with its picture.
bool usesLargeView(Client& client) {
    const int top = client.interfaces.topLevelInterface;
    if (client.displayMode.isSdResizable()) return top != client.login.loginScreenId && (client.state == Client::LOADING_MAP || client.state == Client::PLAYING || client.state == Client::RECONNECTING);
    return ConsoleProfile::hasLoginScene() || (ConsoleProfile::hasLargeView() && top != client.login.loginScreenId);
}

} // namespace

bool DisplayMode::hasHdView() { return client_.gl.enabled || usesLargeView(client_); }

bool DisplayMode::isSdResizable() { return client_.preferences.sdResizable && !ConsoleProfile::isOn() && !client_.gl.enabled && client_.fullScreenWindow == nullptr; }

void DisplayMode::chooseSdResizable(bool resizable) { client_.preferences.sdResizable = resizable; }

int DisplayMode::rendererMode() { return usesLargeView(client_) ? +SD : getWindowMode(); }

int DisplayMode::modeInGame() { return ConsoleProfile::hasLargeView() || isSdResizable() ? +HD_RESIZABLE : getWindowMode(); }

int DisplayMode::getWindowMode() {
    if (usesLargeView(client_)) return HD_RESIZABLE;  // the server and the scripts choose the interfaces by it
    Hidden& my = *hidden;
    if (client_.fullScreenWindow != nullptr) return FULL_SCREEN;
    if (!client_.gl.enabled) return SD;
    return my.isResizable ? HD_RESIZABLE : HD_FIXED;
}

void DisplayMode::setWindowMode(bool replaceCanvas, int newMode, int width, int height) {
    canvasReplaceTime = 0;
    if (ConsoleProfile::isOn()) newMode = ConsoleProfile::isSd() ? SD : HD_RESIZABLE;  // the ones that fit its picture
    const int mode = ConsoleProfile::hasLargeView() ? (int)SD : rendererMode();
    if (newMode == FULL_SCREEN || mode == FULL_SCREEN) replaceCanvas = true;
    const bool isRendererNew = (mode != SD) != (newMode != SD) || (replaceCanvas && newMode != SD);
    change(replaceCanvas, newMode, isRendererNew, mode, width, height);
}

void DisplayMode::change(bool replaceCanvas, int newMode, bool isRendererNew, int oldMode, int width, int height) {
    Hidden& my = *hidden;
    if (isRendererNew) client_.gl.quit();
    useFullScreen(client_, newMode, width, height);
    if (newMode == FULL_SCREEN && client_.fullScreenWindow == nullptr) return change(true, client_.preferences.windowMode, true, oldMode, -1, -1);
    client_.placeCanvas(newMode == SD && usesLargeView(client_) ? getWindowMode() : newMode);  // a large view in SD is laid out as HD's, whatever draws it
    if (replaceCanvas) client_.renewCanvas();

    if (newMode == SD && oldMode != SD) client_.gl.tryContext(*client_.window());
    if (isRendererNew && newMode != SD) {
        if (!my.wasHd) {
            tellLoading(client_);
            client_.raster.frameBuffer = oldMode == SD ? FrameBuffer::create(client_, 765, 503) : nullptr;
            my.wasHd = true;
        }
        client_.gl.init(*client_.window(), client_.preferences.antiAliasingMode * 2);
    }
    if (!client_.gl.enabled && newMode != SD) return change(true, SD, true, oldMode, -1, -1);

    if (newMode != SD && oldMode == SD) useHdResources(client_);
    else if (newMode == SD && oldMode != SD) useSdResources(client_);
    client_.fitPicture();
    client_.scene.levelsHidden = !client_.scene.allLevelsAreVisible();
    if (isRendererNew) client_.reloadForRenderer();
    my.isResizable = newMode == HD_RESIZABLE;
    if (client_.interfaces.topLevelInterface != -1) InterfaceLayout::fitAll(client_, true);
    if (client_.protocol.socket != nullptr && (client_.state == Client::PLAYING || client_.state == Client::LOADING_MAP)) ClientProt::sendWindowDetails(client_);
    client_.screenAreas.redrawAll();
    client_.fullRedraw = true;
}

const std::vector<platform::DisplayModeInfo>& DisplayMode::fullScreenModes() {
    static const std::vector<platform::DisplayModeInfo> all = [] {
        std::vector<platform::DisplayModeInfo> modes;
        for (const platform::DisplayModeInfo& mode : platform::displayModes()) {
            if ((mode.bitDepth > 0 && mode.bitDepth < 24) || mode.width < 800 || mode.height < 600) continue;
            const auto same = std::find_if(modes.begin(), modes.end(), [&](const platform::DisplayModeInfo& other) { return other.width == mode.width && other.height == mode.height; });
            if (same == modes.end()) modes.push_back(mode);
            else if (mode.bitDepth > same->bitDepth) *same = mode;
        }
        std::stable_sort(modes.begin(), modes.end(), [](const platform::DisplayModeInfo& a, const platform::DisplayModeInfo& b) { return a.width * a.height < b.width * b.height; });
        return modes;
    }();
    return all;
}

} // namespace rt4
