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

void useFullScreen(int newMode, int width, int height) {
    if (theClient().fullScreenWindow != nullptr && (newMode != DisplayMode::FULL_SCREEN || width != theClient().preferences.fullScreenWidth || height != theClient().preferences.fullScreenHeight))
        theClient().fullScreen.leave(theClient().fullScreenWindow);
    if (newMode != DisplayMode::FULL_SCREEN || theClient().fullScreenWindow != nullptr) return;
    theClient().fullScreenWindow = theClient().fullScreen.enter(width, height);
    if (theClient().fullScreenWindow == nullptr) return;
    theClient().preferences.fullScreenWidth = width;
    theClient().preferences.fullScreenHeight = height;
    theClient().preferences.write();
}

// The first time it takes a while: says so, with the software renderer
void tellLoading() {
    theClient().scene.clear();
    theClient().raster.frameBuffer = FrameBuffer::create(theClient().canvasWidth, theClient().canvasHeight);
    theClient().raster.clear();
    if (theClient().state == Client::LOADING) LoadingBar::render(true, theClient().fonts.b12Full);
    else theClient().fonts.drawTextOnScreen(false, LocalizedText::of(Phrase::LOADING));
    theClient().raster.frameBuffer->show();
    theClient().paintFrameLetterbox();
}

void useHdResources() {
    theClient().raster.frameBuffer = nullptr;
    theClient().rasteriser.sortsByQuicksort = true;
    theClient().rasteriser.textures->setCapacity(200);
    if (theClient().preferences.highDetailLighting) theClient().displayMode.useBrightness();
    theClient().miniMenu.clearSprites();
}

void useSdResources() {
    theClient().raster.frameBuffer = FrameBuffer::create(765, 503);
    theClient().rasteriser.sortsByQuicksort = false;
    theClient().rasteriser.textures->setCapacity(20);
    if (theClient().preferences.highDetailLighting) theClient().displayMode.useBrightness();
    theClient().miniMenu.clearSprites();
}

} // namespace

void DisplayMode::useBrightness() {
    static const float EXPONENTS[] = {0.9f, 0.8f, 0.7f, 0.6f};
    const int brightness = theClient().preferences.brightness;
    if (theClient().gl.enabled && theClient().preferences.highDetailLighting) theClient().rasteriser.setBrightness(0.7f);
    else if (brightness >= 1 && brightness <= 4) theClient().rasteriser.setBrightness(EXPONENTS[brightness - 1]);
}

struct DisplayMode::Hidden {
    bool isResizable = false;
    bool wasHd = false;  // since the client started
};

namespace {

typedef DisplayMode::Hidden Hidden;

} // namespace

DisplayMode::DisplayMode() : hidden(new Hidden()) {}
DisplayMode::~DisplayMode() = default;

int DisplayMode::getWindowMode() {
    Hidden& my = *hidden;
    if (theClient().fullScreenWindow != nullptr) return FULL_SCREEN;
    if (!theClient().gl.enabled) return SD;
    return my.isResizable ? HD_RESIZABLE : HD_FIXED;
}

void DisplayMode::setWindowMode(bool replaceCanvas, int newMode, int width, int height) {
    canvasReplaceTime = 0;
    const int mode = getWindowMode();
    if (newMode == FULL_SCREEN || mode == FULL_SCREEN) replaceCanvas = true;
    const bool isRendererNew = (mode != SD) != (newMode != SD) || (replaceCanvas && newMode != SD);
    change(replaceCanvas, newMode, isRendererNew, mode, width, height);
}

void DisplayMode::change(bool replaceCanvas, int newMode, bool isRendererNew, int oldMode, int width, int height) {
    Hidden& my = *hidden;
    if (isRendererNew) theClient().gl.quit();
    useFullScreen(newMode, width, height);
    if (newMode == FULL_SCREEN && theClient().fullScreenWindow == nullptr) return change(true, theClient().preferences.windowMode, true, oldMode, -1, -1);
    theClient().placeCanvas(newMode);
    if (replaceCanvas) theClient().renewCanvas();

    if (newMode == SD && oldMode != SD) theClient().gl.tryContext(*theClient().window());
    if (isRendererNew && newMode != SD) {
        if (!my.wasHd) {
            tellLoading();
            theClient().raster.frameBuffer = oldMode == SD ? FrameBuffer::create(765, 503) : nullptr;
            my.wasHd = true;
        }
        theClient().gl.init(*theClient().window(), theClient().preferences.antiAliasingMode * 2);
    }
    if (!theClient().gl.enabled && newMode != SD) return change(true, SD, true, oldMode, -1, -1);

    if (newMode != SD && oldMode == SD) useHdResources();
    else if (newMode == SD && oldMode != SD) useSdResources();
    theClient().scene.levelsHidden = !theClient().scene.allLevelsAreVisible();
    if (isRendererNew) theClient().reloadForRenderer();
    my.isResizable = newMode == HD_RESIZABLE;
    if (theClient().interfaces.topLevelInterface != -1) InterfaceLayout::fitAll(true);
    if (theClient().protocol.socket != nullptr && (theClient().state == Client::PLAYING || theClient().state == Client::LOADING_MAP)) ClientProt::sendWindowDetails();
    theClient().screenAreas.redrawAll();
    theClient().fullRedraw = true;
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
