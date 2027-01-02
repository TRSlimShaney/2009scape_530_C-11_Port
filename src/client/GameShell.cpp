#include "client/GameShell.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <thread>

#include "core/Options.h"
#include "client/Icon.h"
#include "config/GlobalJsonConfig.h"
#include "config/ConsoleProfile.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/ErrorLog.h"
#include "core/MonotonicClock.h"
#include "core/OneThread.h"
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
#include "net/LoginManager.h"
#include "ui/Keyboard.h"
#include "ui/Mouse.h"
#include "ui/PortMenu.h"
#include "ui/TitleScreen.h"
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

GameShell::GameShell(Client& client) : client_(client), hidden(new Hidden()) {}
GameShell::~GameShell() = default;

void GameShell::fitCanvas(int mode) {
    Hidden& my = *hidden;
    // How wide it looks, in pixels as high as they are wide
    const double looksWide = ConsoleProfile::isWide() ? frameHeight * 16 / 9.0 : frameWidth;
    const double scale = mode >= 2 ? std::min(client_.preferences.hudScale / 100.0, std::min(looksWide / 765.0, frameHeight / 503.0)) : 1.0;
    canvasScale = my.scaleX = my.scaleY = 1.0;
    // On a console's picture the interfaces are made smaller to fit: the original has no layout for less than 765 by 503.
    if (!ConsoleProfile::isNative() && (scale > 1.0 || (scale < 1.0 && ConsoleProfile::isOn()))) {
        canvasWidth = std::max((int)(looksWide / scale + 0.5), 765);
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
    const bool isFixed = mode < 2 && !ConsoleProfile::isWide();
    canvasWidth = isFixed ? 765 : frameWidth;
    canvasHeight = isFixed ? 503 : frameHeight;
    leftMargin = isFixed ? (frameWidth - 765) / 2 : 0;
    topMargin = 0;
    fitCanvas(mode);
    if (client_.gl.enabled) client_.gl.setCanvasSize(canvasWidth, canvasHeight);
    window()->setCanvas({leftMargin, topMargin, canvasWidth, canvasHeight});
}

void GameShell::useConsolePicture() {
    const platform::Window::Size shape = ConsoleProfile::isWide() ? platform::Window::Size{16, 9} : platform::Window::Size{4, 3};
    // At least as large as the picture on both sides
    const int least = std::max(ConsoleProfile::height(), (ConsoleProfile::width() * shape.height + shape.width - 1) / shape.width);
    const int height = std::max(mainWindow->shownSize().height, ConsoleProfile::isWide() && !ConsoleProfile::isSd() ? +ConsoleProfile::HEIGHT : least);
    mainWindow->setPicture({ConsoleProfile::width(), ConsoleProfile::height()}, shape, !ConsoleProfile::isSd(),
                           ConsoleProfile::isSd() ? platform::Window::Size{ConsoleProfile::SD_OUTPUT_WIDTH, ConsoleProfile::SD_OUTPUT_HEIGHT} : platform::Window::Size{0, 0});
    mainWindow->setSize((height * shape.width + shape.height - 1) / shape.height, height);
    placeCanvas(client_.displayMode.getWindowMode());
    fitPicture();
}

void GameShell::fitPicture() {
    const Owned<FrameBuffer>& picture = client_.raster.frameBuffer;
    if (!client_.gl.enabled && picture != nullptr && (picture->width != canvasWidth || picture->height != canvasHeight)) client_.raster.frameBuffer = FrameBuffer::create(client_, canvasWidth, canvasHeight);
}

bool GameShell::fitToInterface() {
    if (!ConsoleProfile::isOn()) {
        const int width = canvasWidth, height = canvasHeight;
        if (!client_.preferences.sdResizable || client_.gl.enabled) return false;
        placeCanvas(client_.displayMode.getWindowMode());
        if (canvasWidth == width && canvasHeight == height) return false;
        fitPicture();
        fullRedraw = true;
        return true;
    }
    const int top = client_.interfaces.topLevelInterface;
    const bool isLogin = top == client_.login.loginScreenId, isSmall = ConsoleProfile::hasLoginScene() && !client_.titleScreen.hasWideForm();
    const bool isOther = ConsoleProfile::setInGame(top != -1 && (!isLogin || isSmall));
    if (isOther) useConsolePicture();
    return isOther;
}

void GameShell::updateCanvasSize() {
    placeCanvas(client_.displayMode.getWindowMode());
    fitPicture();
    if (client_.interfaces.topLevelInterface != -1) InterfaceLayout::fitAll(client_, true);
    paintFrameLetterbox();
}

void GameShell::renewCanvas() {
    Hidden& my = *hidden;
    if (mainWindow != nullptr) mainWindow->removeCanvas();
    window()->setCanvas({leftMargin, topMargin, canvasWidth, canvasHeight});
    client_.keyboard.releaseAll();
    client_.mouse.letGo();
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
    if (client_.jsonConfig != nullptr) {
        const std::string& address = client_.jsonConfig->ip_management;
        if (address == "play.2009scape.org") title = "2009Scape [Live]";
        else if (address != "test.2009scape.org") title = "2009Scape [Local]";
    }
    if (client_.players.self != nullptr) title += client_.players.self->username.isMissing() ? " - At Login" : " - " + client_.players.self->username.toUtf8();
    if (mainWindow != nullptr) mainWindow->setTitle(title);
}

// ---- what the window tells ---------------------------------------------------------------------

void GameShell::leave() { Hidden& my = *hidden; my.isLeaving = true; }

void GameShell::closing() {
    Hidden& my = *hidden;
    if (my.isLeaving.exchange(true)) return;
    if (OneThread::isOn()) return;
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
        client_.keyboard.releaseAll();
        client_.mouse.letGo();
    }
}

void GameShell::uncovered() {
    Hidden& my = *hidden;
    fullRedraw = true;
    if (!client_.gl.enabled && MonotonicClock::currentTimeMillis() - my.canvasTime > 1000) replaceCanvas = true;
}

void GameShell::keyPressed(int key) { client_.keyboard.press(key); }
void GameShell::keyReleased(int key) { client_.keyboard.release(key); }
void GameShell::typed(int c) { client_.keyboard.typeLetter(c); }

void GameShell::mouseMoved(int x, int y) {
    client_.mouse.idleLoops = 0;
    client_.mouse.moveTo(x, y);
}

void GameShell::mouseLeft() { mouseMoved(-1, -1); }

void GameShell::mousePressed(int x, int y, bool isRight) {
    mouseMoved(x, y);
    client_.mouse.click(isRight ? 2 : 1);
    client_.mouse.hold(isRight ? 2 : 1);
}

void GameShell::mouseReleased() {
    client_.mouse.idleLoops = 0;
    client_.mouse.letGo();
}

void GameShell::wheelTurned(int by) { client_.mouse.turnWheel(by); }

// ---- the loop ----------------------------------------------------------------------------------

void GameShell::setFpsTarget(int fps) { Hidden& my = *hidden; my.frameTime = SECOND / std::max(fps, 1); }

void GameShell::configureTargetFPS() {
    int fps = 0;
    std::string option;
    if (options::get("clientFps", option)) fps = Text(option).toNumber();
    if (fps == 0) fps = client_.preferences.frameLimit;  // not in the original: the port menu's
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
    canvasWidth = frameWidth = ConsoleProfile::isOn() ? ConsoleProfile::width() : 1024;
    canvasHeight = frameHeight = ConsoleProfile::isOn() ? ConsoleProfile::height() : 768;
    mainWindow.reset(new platform::Window());
    platform::setWindowListener(this);
    mainWindow->setSize(frameWidth, frameHeight);
    mainWindow->show();
    mainWindow->toFront();
    mainWindow->setIcon(ICON, ICON_WIDTH, ICON_HEIGHT);
    mainWindow->center();
    configureTargetFPS();
    UserFolder::find();
    if (OneThread::isOn()) run();
    else std::thread([this] { run(); }).detach();
}

void GameShell::run() {
    try {
        renewCanvas();
        client_.raster.frameBuffer = FrameBuffer::create(client_, canvasWidth, canvasHeight);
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
        if (OneThread::isOn()) platform::catchUp();
        // The original counted from when it last looked, which was late by some of a frame: in one of eight frames
        // two steps came at once.
        for (int steps = timer.count(STEP); steps > 0; steps--) {
            client_.smoothMotion.beforeStep();
            updateGame();
        }
        if (sinceDraw < my.frameTime) continue;
        const int64_t due = my.frameTime;  // it can change on the way
        renderDelta = now - lastFrame;
        lastFrame = now;
        client_.padControls.frame((double)renderDelta / SECOND);  // not in the original
        turnCamera();
        client_.smoothMotion.setPart(1.0 - (double)timer.untilNext() / (STEP * 1000000));
        redraw();
        if (OneThread::isOn()) platform::catchUp();  // shows it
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
    client_.portMenu.frame();  // not in the original
    client_.textureDetail.frame();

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
    const auto isDown = [this](Keyboard::Key key) { return (bool)client_.keyboard.pressedKeys.at(key); };
    const bool up = isDown(Keyboard::KEY_UP), down = isDown(Keyboard::KEY_DOWN), left = isDown(Keyboard::KEY_LEFT), right = isDown(Keyboard::KEY_RIGHT);
    if (!up && !down && !left && !right) return;
    if (up || down) client_.camera.pitch += up ? calcRenderDelta(18.0) : -calcRenderDelta(18.0);
    if (left || right) client_.camera.yaw += left ? -calcRenderDelta(24.0) : calcRenderDelta(24.0);
    client_.camera.limitAngles();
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
