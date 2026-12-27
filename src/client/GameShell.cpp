#include "client/GameShell.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <thread>

#include "core/Options.h"
#include "client/Icon.h"
#include "config/GlobalJsonConfig.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/ErrorLog.h"
#include "core/MonotonicClock.h"
#include "core/Text.h"
#include "core/Timer.h"
#include "cache/UserFolder.h"
#include "gamepad/PadControls.h"
#include "graphics/FrameBuffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/TextureDetail.h"
#include "platform/Platform.h"
#include "platform/Scaling.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/Mouse.h"
#include "ui/PortMenu.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SmoothMotion.h"

namespace rt4 {

namespace {

const int64_t SECOND = 1000000000;  // nanoseconds
const int STEP = 20;                // milliseconds, of the game

} // namespace

// ---- the windows -------------------------------------------------------------------------------

platform::Window* GameShell::window() { return fullScreenWindow != nullptr ? fullScreenWindow.get() : mainWindow.get(); }

double GameShell::hudScaleLimit(int width, int height) { return std::min(width / 765.0, height / 503.0); }

struct GameShell::Hidden {
    std::atomic<bool> hasFocus{true};
    std::atomic<int64_t> canvasTime{0};  // when the canvas was made
    double scaleX = 1.0, scaleY = 1.0;  // canvasScale, exactly: the canvas is a whole number of pixels
    int64_t frameTime = STEP * 1000000;   // nanoseconds, from one to the next
    std::atomic<bool> isLeaving{false}, isShutDown{false};
    double rates[5] = {};  // how many frames there were each second, at the last moments
    int nextRate = 0;
    int64_t nextRateTime = 0;
    int frames = 0;  // since all was drawn again
};

namespace {

typedef GameShell::Hidden Hidden;

} // namespace

GameShell::GameShell() : hidden(new Hidden()) {}
GameShell::~GameShell() = default;

void GameShell::fitCanvas(int mode) {
    Hidden& my = *hidden;
    const double scale = mode >= 2 ? std::min(theClient().preferences.hudScale / 100.0, hudScaleLimit(frameWidth, frameHeight)) : 1.0;
    canvasScale = my.scaleX = my.scaleY = 1.0;
    if (scale > 1.0) {
        canvasWidth = std::max((int)(frameWidth / scale + 0.5), 765);
        canvasHeight = std::max((int)(frameHeight / scale + 0.5), 503);
        canvasScale = scale;
        my.scaleX = (double)frameWidth / canvasWidth;
        my.scaleY = (double)frameHeight / canvasHeight;
    }
    platform::Scaling::fillWindow(hudScaled());
}

bool GameShell::hudScaled() { Hidden& my = *hidden; return my.scaleX != 1.0 || my.scaleY != 1.0; }

// At its own size the original's rounding, for which a negative place is one further. Otherwise the edges are
// rounded, not the length, so that what meets on the canvas meets in the window.
int GameShell::windowX(int x) { Hidden& my = *hidden; return hudScaled() ? (int)std::floor(x * my.scaleX + 0.5) : truncToInt(x + 0.5); }
int GameShell::windowY(int y) { Hidden& my = *hidden; return hudScaled() ? (int)std::floor(y * my.scaleY + 0.5) : truncToInt(y + 0.5); }
int GameShell::windowWidth(int x, int width) { return hudScaled() ? windowX(x + width) - windowX(x) : windowX(width); }
int GameShell::windowHeight(int y, int height) { return hudScaled() ? windowY(y + height) - windowY(y) : windowY(height); }

void GameShell::placeCanvas(int mode) {
    const platform::Window::Size size = window()->size();
    frameWidth = size.width;
    frameHeight = size.height;
    const bool isFixed = mode < 2;
    canvasWidth = isFixed ? 765 : frameWidth;
    canvasHeight = isFixed ? 503 : frameHeight;
    leftMargin = isFixed ? (frameWidth - 765) / 2 : 0;
    topMargin = 0;
    fitCanvas(mode);
    if (theClient().gl.enabled) theClient().gl.setCanvasSize(canvasWidth, canvasHeight);
    window()->setCanvas({leftMargin, topMargin, canvasWidth, canvasHeight});
}

void GameShell::updateCanvasSize() {
    placeCanvas(theClient().displayMode.getWindowMode());
    if (theClient().interfaces.topLevelInterface != -1) InterfaceLayout::fitAll(true);
    paintFrameLetterbox();
}

void GameShell::renewCanvas() {
    Hidden& my = *hidden;
    if (mainWindow != nullptr) mainWindow->removeCanvas();
    window()->setCanvas({leftMargin, topMargin, canvasWidth, canvasHeight});
    theClient().keyboard.releaseAll();
    theClient().mouse.letGo();
    my.hasFocus = true;
    focus = true;
    fullRedraw = true;
    replaceCanvas = false;
    my.canvasTime = MonotonicClock::currentTimeMillis();
}

void GameShell::paintFrameLetterbox() {
    const int right = frameWidth - leftMargin - canvasWidth, bottom = frameHeight - topMargin - canvasHeight;
    platform::Window& in = *window();
    if (leftMargin > 0) in.fill({0, 0, leftMargin, frameHeight}, 0);
    if (topMargin > 0) in.fill({0, 0, frameWidth, topMargin}, 0);
    if (right > 0) in.fill({frameWidth - right, 0, right, frameHeight}, 0);
    if (bottom > 0) in.fill({0, frameHeight - bottom, frameWidth, bottom}, 0);
}

void GameShell::setWindowTitle() {
    std::string title = "2009Scape [Test]";
    if (theClient().jsonConfig != nullptr) {
        const std::string& address = theClient().jsonConfig->ip_management;
        if (address == "play.2009scape.org") title = "2009Scape [Live]";
        else if (address != "test.2009scape.org") title = "2009Scape [Local]";
    }
    if (theClient().players.self != nullptr) title += theClient().players.self->username.isMissing() ? " - At Login" : " - " + theClient().players.self->username.toUtf8();
    if (mainWindow != nullptr) mainWindow->setTitle(title);
}

// ---- what the window tells ---------------------------------------------------------------------

void GameShell::leave() { Hidden& my = *hidden; my.isLeaving = true; }

void GameShell::closing() {
    Hidden& my = *hidden;
    if (my.isLeaving.exchange(true)) return;
    // The game leaves by itself, unless it hangs.
    std::thread([this] {
        platform::sleep(5000);
        shutdown();
    }).detach();
}

void GameShell::focusChanged(bool hasFocus) {
    Hidden& my = *hidden;
    my.hasFocus = hasFocus;
    if (hasFocus) {
        fullRedraw = true;
    } else {
        theClient().keyboard.releaseAll();
        theClient().mouse.letGo();
    }
}

void GameShell::uncovered() {
    Hidden& my = *hidden;
    fullRedraw = true;
    if (!theClient().gl.enabled && MonotonicClock::currentTimeMillis() - my.canvasTime > 1000) replaceCanvas = true;
}

void GameShell::keyPressed(int key) { theClient().keyboard.press(key); }
void GameShell::keyReleased(int key) { theClient().keyboard.release(key); }
void GameShell::typed(int c) { theClient().keyboard.typeLetter(c); }

void GameShell::mouseMoved(int x, int y) {
    theClient().mouse.idleLoops = 0;
    theClient().mouse.moveTo(x, y);
}

void GameShell::mouseLeft() { mouseMoved(-1, -1); }

void GameShell::mousePressed(int x, int y, bool isRight) {
    mouseMoved(x, y);
    theClient().mouse.click(isRight ? 2 : 1);
    theClient().mouse.hold(isRight ? 2 : 1);
}

void GameShell::mouseReleased() {
    theClient().mouse.idleLoops = 0;
    theClient().mouse.letGo();
}

void GameShell::wheelTurned(int by) { theClient().mouse.turnWheel(by); }

// ---- the loop ----------------------------------------------------------------------------------

void GameShell::setFpsTarget(int fps) { Hidden& my = *hidden; my.frameTime = SECOND / std::max(fps, 1); }

void GameShell::configureTargetFPS() {
    int fps = 0;
    std::string option;
    if (options::get("clientFps", option)) fps = Text(option).toNumber();
    if (fps == 0) fps = theClient().preferences.frameLimit;  // not in the original: the port menu's
    setFpsTarget(fps == 0 ? displayFps() : fps);
}

int GameShell::displayFps() {
    const int rate = platform::displayRefreshRate();
    return rate == 0 ? 60 : rate;
}

double GameShell::calcRenderDelta(double value) { return value * value * (double)renderDelta / SECOND; }

void GameShell::resetTimer() { timer.reset(); }

void GameShell::error(const std::string& name) {
    if (hasError_) return;
    hasError_ = true;
    printLine("error_game_" + name);
}

void GameShell::startApplication() {
    canvasWidth = frameWidth = 1024;
    canvasHeight = frameHeight = 768;
    mainWindow.reset(new platform::Window());
    platform::setWindowListener(this);
    mainWindow->setSize(frameWidth, frameHeight);
    mainWindow->show();
    mainWindow->toFront();
    mainWindow->setIcon(ICON, ICON_WIDTH, ICON_HEIGHT);
    mainWindow->center();
    configureTargetFPS();
    UserFolder::find();
    std::thread([this] { run(); }).detach();
}

void GameShell::run() {
    try {
        renewCanvas();
        theClient().raster.frameBuffer = FrameBuffer::create(canvasWidth, canvasHeight);
        mainInit();
        timer.reset();
        loop();
    } catch (const std::exception& e) {
        reportError(e);
        error("crash");
    }
    shutdown();
}

void GameShell::loop() {
    Hidden& my = *hidden;
    int64_t lastDraw = 0;   // the last one was due then
    int64_t lastFrame = 0;  // and really was then
    while (!my.isLeaving) {
        const int64_t now = MonotonicClock::nanoseconds(), sinceDraw = now - lastDraw;
        platform::sleep(std::min(timer.untilNext(), my.frameTime - sinceDraw) / 1000000);
        // The original counted from when it last looked, which was late by some of a frame: in one of eight frames
        // two steps came at once.
        for (int steps = timer.count(STEP); steps > 0; steps--) {
            theClient().smoothMotion.beforeStep();
            updateGame();
        }
        if (sinceDraw < my.frameTime) continue;
        const int64_t due = my.frameTime;  // it can change on the way
        renderDelta = now - lastFrame;
        lastFrame = now;
        theClient().padControls.frame((double)renderDelta / SECOND);  // not in the original
        turnCamera();
        theClient().smoothMotion.setPart(1.0 - (double)timer.untilNext() / (STEP * 1000000));
        redraw();
        platform::noteFrame();
        // The original waited a whole frame from however late the last one was, so the rate fell short of the limit and
        // wandered. A late frame now shortens the next wait, unless it is so late that there is nothing to
        // catch up with.
        lastDraw = sinceDraw < 2 * due ? lastDraw + due : now;
        std::this_thread::yield();
    }
}

void GameShell::updateGame() {
    Hidden& my = *hidden;
    focus = my.hasFocus;
    setWindowTitle();
    mainLoop();
}

void GameShell::redraw() {
    Hidden& my = *hidden;
    theClient().portMenu.frame();  // not in the original
    theClient().textureDetail.frame();

    // The rate, as an average of what it was at five moments
    const int64_t now = MonotonicClock::nanoseconds();
    if (now > my.nextRateTime) {
        my.rates[my.nextRate] = (double)SECOND / (double)renderDelta;
        my.nextRate = (my.nextRate + 1) % 5;
        double total = 0.0;
        for (double rate : my.rates) total += rate;
        framesPerSecond = std::ceil(total / 5);
        my.nextRateTime = now + SECOND;
    }

    if (++my.frames > 50) {
        my.frames = 0;
        fullRedraw = true;
    }
    mainRedraw();
}

void GameShell::turnCamera() {
    const auto isDown = [](Keyboard::Key key) { return (bool)theClient().keyboard.pressedKeys.at(key); };
    const bool up = isDown(Keyboard::KEY_UP), down = isDown(Keyboard::KEY_DOWN), left = isDown(Keyboard::KEY_LEFT), right = isDown(Keyboard::KEY_RIGHT);
    if (!up && !down && !left && !right) return;
    if (up || down) theClient().camera.pitch += up ? calcRenderDelta(18.0) : -calcRenderDelta(18.0);
    if (left || right) theClient().camera.yaw += left ? -calcRenderDelta(24.0) : calcRenderDelta(24.0);
    theClient().camera.limitAngles();
}

void GameShell::shutdown() {
    Hidden& my = *hidden;
    if (my.isShutDown.exchange(true)) return;
    try {
        mainQuit();
    } catch (const std::exception& e) {
        reportError(e);
    }
    platform::exit(0);
}

} // namespace rt4
