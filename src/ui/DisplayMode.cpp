#include "ui/DisplayMode.h"

#include <algorithm>

#include "client/Client.h"
#include "client/GameShell.h"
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
#include "ui/ScreenAreas.h"
#include "world/SceneGraph.h"

namespace rt4 {


namespace {

bool s_isResizable = false;
bool s_wasHd = false;  // since the client started

void useFullScreen(int newMode, int width, int height) {
    if (GameShell::fullScreenWindow != nullptr && (newMode != DisplayMode::FULL_SCREEN || width != Preferences::fullScreenWidth || height != Preferences::fullScreenHeight))
        FullScreen::leave(GameShell::fullScreenWindow);
    if (newMode != DisplayMode::FULL_SCREEN || GameShell::fullScreenWindow != nullptr) return;
    GameShell::fullScreenWindow = FullScreen::enter(width, height);
    if (GameShell::fullScreenWindow == nullptr) return;
    Preferences::fullScreenWidth = width;
    Preferences::fullScreenHeight = height;
    Preferences::write();
}

// The first time it takes a while: says so, with the software renderer
void tellLoading() {
    theClient().scene.clear();
    SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::canvasWidth, GameShell::canvasHeight);
    SoftwareRaster::clear();
    if (Client::state == Client::LOADING) LoadingBar::render(true, Fonts::b12Full);
    else Fonts::drawTextOnScreen(false, LocalizedText::of(Phrase::LOADING));
    SoftwareRaster::frameBuffer->show();
    GameShell::paintFrameLetterbox();
}

void useHdResources() {
    SoftwareRaster::frameBuffer = nullptr;
    SoftwareModel::sortsByQuicksort = true;
    Rasteriser::textures->setCapacity(200);
    if (Preferences::highDetailLighting) theClient().displayMode.useBrightness();
    theClient().miniMenu.clearSprites();
}

void useSdResources() {
    SoftwareRaster::frameBuffer = FrameBuffer::create(765, 503);
    SoftwareModel::sortsByQuicksort = false;
    Rasteriser::textures->setCapacity(20);
    if (Preferences::highDetailLighting) theClient().displayMode.useBrightness();
    theClient().miniMenu.clearSprites();
}

} // namespace

void DisplayMode::useBrightness() {
    static const float EXPONENTS[] = {0.9f, 0.8f, 0.7f, 0.6f};
    const int brightness = Preferences::brightness;
    if (GlRenderer::enabled && Preferences::highDetailLighting) Rasteriser::setBrightness(0.7f);
    else if (brightness >= 1 && brightness <= 4) Rasteriser::setBrightness(EXPONENTS[brightness - 1]);
}

int DisplayMode::getWindowMode() {
    if (GameShell::fullScreenWindow != nullptr) return FULL_SCREEN;
    if (!GlRenderer::enabled) return SD;
    return s_isResizable ? HD_RESIZABLE : HD_FIXED;
}

void DisplayMode::setWindowMode(bool replaceCanvas, int newMode, int width, int height) {
    canvasReplaceTime = 0;
    const int mode = getWindowMode();
    if (newMode == FULL_SCREEN || mode == FULL_SCREEN) replaceCanvas = true;
    const bool isRendererNew = (mode != SD) != (newMode != SD) || (replaceCanvas && newMode != SD);
    change(replaceCanvas, newMode, isRendererNew, mode, width, height);
}

void DisplayMode::change(bool replaceCanvas, int newMode, bool isRendererNew, int oldMode, int width, int height) {
    if (isRendererNew) GlRenderer::quit();
    useFullScreen(newMode, width, height);
    if (newMode == FULL_SCREEN && GameShell::fullScreenWindow == nullptr) return change(true, Preferences::windowMode, true, oldMode, -1, -1);
    GameShell::placeCanvas(newMode);
    if (replaceCanvas) Client::instance->renewCanvas();

    if (newMode == SD && oldMode != SD) GlRenderer::tryContext(*GameShell::window());
    if (isRendererNew && newMode != SD) {
        if (!s_wasHd) {
            tellLoading();
            SoftwareRaster::frameBuffer = oldMode == SD ? FrameBuffer::create(765, 503) : nullptr;
            s_wasHd = true;
        }
        GlRenderer::init(*GameShell::window(), Preferences::antiAliasingMode * 2);
    }
    if (!GlRenderer::enabled && newMode != SD) return change(true, SD, true, oldMode, -1, -1);

    if (newMode != SD && oldMode == SD) useHdResources();
    else if (newMode == SD && oldMode != SD) useSdResources();
    theClient().scene.levelsHidden = !theClient().scene.allLevelsAreVisible();
    if (isRendererNew) Client::reloadForRenderer();
    s_isResizable = newMode == HD_RESIZABLE;
    if (theClient().interfaces.topLevelInterface != -1) InterfaceLayout::fitAll(true);
    if (theClient().protocol.socket != nullptr && (Client::state == Client::PLAYING || Client::state == Client::LOADING_MAP)) ClientProt::sendWindowDetails();
    theClient().screenAreas.redrawAll();
    GameShell::fullRedraw = true;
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
