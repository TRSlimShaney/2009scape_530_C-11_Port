#include "ui/DisplayMode.h"

#include <algorithm>

#include "client/client.h"
#include "client/GameShell.h"
#include "config/Preferences.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "core/ThreadUtils.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "graphics/Textures.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareModel.h"
#include "graphics/SoftwareRaster.h"
#include "net/ClientProt.h"
#include "net/Connection.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "ui/FullScreen.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/LoadingBar.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseWheel.h"
#include "ui/InterfaceLayout.h"
#include "ui/ScreenAreas.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

bool DisplayMode::start_GLRenderer = false;
bool DisplayMode::resizable = false;
int64_t DisplayMode::canvasReplaceTime = INT64_C(0);
bool DisplayMode::resizableSD = false;

void DisplayMode::setWindowMode(bool replaceCanvas, int newMode, int width, int height) {
    canvasReplaceTime = INT64_C(0);
    int currentMode = getWindowMode();
    if ((newMode == 3) || (currentMode == 3)) {
        replaceCanvas = true;
    }
    bool useHD = currentMode > 0 != newMode > 0;
    if (replaceCanvas && newMode > 0 && !resizableSD) {
        useHD = true;
    }
    setWindowMode(replaceCanvas, newMode, useHD, currentMode, width, height);
}

int DisplayMode::getWindowMode() {
    if (GameShell::fullScreenFrame != nullptr) {
        return 3;
    } else if ((GlRenderer::enabled && DisplayMode::resizable) || resizableSD) {
        return 2;
    } else if (GlRenderer::enabled && !resizable) {
        return 1;
    } else {
        return 0;
    }
}

void DisplayMode::setWindowMode(bool replaceCanvas, int newMode, bool useHD, int currentMode, int width, int height) {
    if (useHD) {
        GlRenderer::quit();
    }
    if (GameShell::fullScreenFrame != nullptr && ((newMode != 3) || (width != Preferences::fullScreenWidth) || (height != Preferences::fullScreenHeight))) {
        FullScreen::leave(GameShell::fullScreenFrame);
        GameShell::fullScreenFrame = nullptr;
    }
    if (newMode == 3 && GameShell::fullScreenFrame == nullptr) {
        GameShell::fullScreenFrame = FullScreen::enter(width, height);
        if (GameShell::fullScreenFrame != nullptr) {
            Preferences::fullScreenHeight = height;
            Preferences::fullScreenWidth = width;
            Preferences::write();
        }
    }
    if (newMode == 3 && GameShell::fullScreenFrame == nullptr) {
        setWindowMode(true, Preferences::favoriteWorlds, true, currentMode, -1, -1);
        return;
    }
    const Ref<jext::java_awt_Container> container = GameShell::window();
    GameShell::frameWidth = container->getSize()->width;
    GameShell::frameHeight = container->getSize()->height;
    Ref<jext::java_awt_Insets> insets;
    if (static_cast<const Object*>(GameShell::frame.get()) == static_cast<const Object*>(container.get())) {
        insets = GameShell::frame->getInsets();
        GameShell::frameWidth -= insets->right + insets->left;
        GameShell::frameHeight -= insets->bottom + insets->top;
    }
    if ((newMode >= 2) || resizableSD) {
        GameShell::canvasWidth = GameShell::frameWidth;
        GameShell::canvasHeight = GameShell::frameHeight;
        GameShell::leftMargin = 0;
        GameShell::topMargin = 0;
    } else {
        GameShell::topMargin = 0;
        GameShell::leftMargin = (GameShell::frameWidth - 765) / 2;
        GameShell::canvasWidth = 765;
        GameShell::canvasHeight = 503;
    }
    GameShell::fitCanvas(newMode);
    if (replaceCanvas) {
        Keyboard::stop(GameShell::canvas);
        Mouse::stop(GameShell::canvas);
        if (client::mouseWheel != nullptr) {
            client::mouseWheel->stop(GameShell::canvas);
        }
        client::instance->addCanvas();
        Keyboard::start(GameShell::canvas);
        Mouse::start(GameShell::canvas);
        if (client::mouseWheel != nullptr) {
            client::mouseWheel->start(GameShell::canvas);
        }
    } else {
        if (GlRenderer::enabled) {
            GlRenderer::setCanvasSize(GameShell::canvasWidth, GameShell::canvasHeight);
        }
        GameShell::canvas->setSize(GameShell::canvasWidth, GameShell::canvasHeight);
        if (static_cast<const Object*>(GameShell::frame.get()) == static_cast<const Object*>(container.get())) {
            insets = GameShell::frame->getInsets();
            GameShell::canvas->setLocation(insets->left + GameShell::leftMargin, insets->top + GameShell::topMargin);
        } else {
            GameShell::canvas->setLocation(GameShell::leftMargin, GameShell::topMargin);
        }
    }
    if (newMode == 0 && currentMode > 0) {
        GlRenderer::tryContext(GameShell::canvas);
    }
    if (useHD && newMode > 0) {
        GameShell::canvas->setIgnoreRepaint(true);
        if (!start_GLRenderer) {
            SceneGraph::clear();
            SoftwareRaster::frameBuffer = nullptr;
            SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::canvasWidth, GameShell::canvasHeight);
            SoftwareRaster::clear();
            if (client::gameState == 5) {
                LoadingBar::render(true, Fonts::b12Full);
            } else {
                Fonts::drawTextOnScreen(false, LocalizedText::LOADING);
            }
            try {
                Ref<jext::java_awt_Graphics> graphics = GameShell::canvas->getGraphics();
                SoftwareRaster::frameBuffer->draw(graphics);
            } catch (const jvm::Exception&) {
            }
            GameShell::paintFrameLetterbox();
            if (currentMode == 0) {
                if (resizableSD) {
                    SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::frameWidth, GameShell::frameHeight);
                } else {
                    SoftwareRaster::frameBuffer = FrameBuffer::create(765, 503);
                }
            } else {
                SoftwareRaster::frameBuffer = nullptr;
            }
            start_GLRenderer = true;
        }
        if (start_GLRenderer) {
            GlRenderer::init(GameShell::canvas, Preferences::antiAliasingMode * 2);
        }
    }
    if (!GlRenderer::enabled && newMode > 0) {
        setWindowMode(true, 0, true, currentMode, -1, -1);
        return;
    }
    if (newMode > 0 && currentMode == 0) {
        GameShell::thread->setPriority(5);
        SoftwareRaster::frameBuffer = nullptr;
        SoftwareModel::sortsByQuicksort = true;
        Rasteriser::textures->setCapacity(200);
        if (Preferences::highDetailLighting) {
            Rasteriser::setBrightness(0.7f);
        }
        MiniMenu::clearSprites();
    } else if (newMode == 0 && currentMode > 0) {
        GameShell::thread->setPriority(1);
        if (resizableSD) {
            SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::frameWidth, GameShell::frameHeight);
        } else {
            SoftwareRaster::frameBuffer = FrameBuffer::create(765, 503);
        }
        SoftwareModel::sortsByQuicksort = false;
        Rasteriser::textures->setCapacity(20);
        if (Preferences::highDetailLighting) {
            if (Preferences::brightness == 1) {
                Rasteriser::setBrightness(0.9f);
            }
            if (Preferences::brightness == 2) {
                Rasteriser::setBrightness(0.8f);
            }
            if (Preferences::brightness == 3) {
                Rasteriser::setBrightness(0.7f);
            }
            if (Preferences::brightness == 4) {
                Rasteriser::setBrightness(0.6f);
            }
        }
        MiniMenu::clearSprites();
    }
    SceneGraph::levelsHidden = !SceneGraph::allLevelsAreVisible();
    if (useHD) {
        client::reloadResourcesOnDisplayModeChange();
    }
    resizable = newMode == 2;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceLayout::fitAll(true);
    }
    if (Protocol::socket != nullptr && ((client::gameState == 30) || (client::gameState == 25))) {
        ClientProt::sendWindowDetails();
    }
    ScreenAreas::redrawAll();
    GameShell::fullRedraw = true;
}

const std::vector<platform::DisplayModeInfo>& DisplayMode::fullScreenModes() {
    static const std::vector<platform::DisplayModeInfo> all = [] {
        std::vector<platform::DisplayModeInfo> modes;
        for (const platform::DisplayModeInfo& mode : FullScreen::modes()) {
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
