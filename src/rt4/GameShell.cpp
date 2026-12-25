#include "rt4/GameShell.h"
#include "platform/Scaling.h"

#include <algorithm>
#include <cmath>
#include "platform/Platform.h"
#include "rt4/Player.h"

#include "rt4/Camera.h"
#include "rt4/DisplayMode.h"
#include "rt4/FrameBuffer.h"
#include "rt4/GameCanvas.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalJsonConfig.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Keyboard.h"
#include "rt4/MonotonicClock.h"
#include "rt4/PlayerList.h"
#include "rt4/PadControls.h"
#include "rt4/PortMenu.h"
#include "rt4/TextureDetail.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SignLink.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/ThreadUtils.h"
#include "rt4/Timer.h"
#include "rt4/TracingException.h"
#include "rt4/gen/Icon.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int64_t> GameShell::logicTimes;
jvm::JArray<int64_t> GameShell::redrawTimes;
jvm::Ref<SignLink> GameShell::signLink;
jvm::Ref<jext::java_awt_Frame> GameShell::frame;
std::atomic<bool> GameShell::focusIn(true);
std::atomic<bool> GameShell::fullRedraw(true);
jvm::Ref<jext::java_awt_Canvas> GameShell::canvas;
jvm::Ref<jext::java_awt_Frame> GameShell::fullScreenFrame;
int GameShell::canvasWidth;
int GameShell::canvasHeight;
int GameShell::leftMargin = 0;
int GameShell::topMargin = 0;
bool GameShell::focus;
std::atomic<bool> GameShell::replaceCanvas(false);
std::atomic<int64_t> GameShell::lastCanvasReplace(INT64_C(0));
jvm::Ref<GameShell> GameShell::instance;
bool GameShell::shutdown_ = false;
int GameShell::logicTimePointer;
int GameShell::frameHeight;
int GameShell::clientBuild;
int GameShell::frameWidth;
bool GameShell::isJava5OrLater = false;
int GameShell::minimumDelay = 1;
double GameShell::VARIABLE_RENDER_RATE = 20.0;
int64_t GameShell::VARIABLE_RENDER_RATE_NS;
constexpr double GameShell::FIXED_UPDATE_RATE;
constexpr int64_t GameShell::FIXED_UPDATE_RATE_NS;
jvm::Ref<jext::java_lang_Thread> GameShell::thread;
int64_t GameShell::killTime = INT64_C(0);
bool GameShell::openWindowJavaScript;
int GameShell::instances = 0;
jvm::Ref<Timer> GameShell::timer;
int GameShell::logicCycles;
int GameShell::redrawTimePointer;
int GameShell::partialRedraws = 500;
double GameShell::framesPerSecond = 0.0;
int GameShell::maxMemory = 64;
jvm::Ref<SignLink> GameShell::signLink2;
double GameShell::canvasScale = 1.0;
double GameShell::subpixelX = 0.5;
double GameShell::subpixelY = 0.5;
double GameShell::canvasScaleX = 1.0;
double GameShell::canvasScaleY = 1.0;
int64_t GameShell::updateDelta = INT64_C(0);
int64_t GameShell::renderDelta = INT64_C(0);

GameShell::GameShell() {
    lastFps = jvm::JArray<double>(5);
}

GameShell::~GameShell() {
}

void GameShell::providesignlink(jvm::Ref<SignLink> signLink) {
    GameShell::signLink = signLink;
    signLink2 = signLink;
}

void GameShell::getMaxMemory() {
    maxMemory = (int)(jvm::runtimeMaxMemory() / INT64_C(1048576)) + 1;
}

void GameShell::flush(jvm::Ref<SignLink> signLink, jvm::Ref<jvm::JObject> source) {
    // Java waits for AWT's event queue to drain, then posts a dummy ActionEvent to it. The port has
    // no AWT event queue (signLink.eventQueue is null), which Java also handles by returning here.
    if (signLink->eventQueue == nullptr) {
        return;
    }
}

void GameShell::resetTimer() {
    timer->reset();
    int i = 0;
    for (i = 0; i < 32; i++) {
        redrawTimes[i] = INT64_C(0);
    }
    for (i = 0; i < 32; i++) {
        logicTimes[i] = INT64_C(0);
    }
    logicCycles = 0;
}

void GameShell::setFpsTarget(int fps) {
    VARIABLE_RENDER_RATE = 1000.0 / (double)fps;
    VARIABLE_RENDER_RATE_NS = (int64_t)jvm::d2i((VARIABLE_RENDER_RATE * 1000000.0));
}

double GameShell::hudScaleLimit(int width, int height) { return std::min(width / 765.0, height / 503.0); }

void GameShell::fitCanvas(int mode) {
    const double scale = mode >= 2 && !DisplayMode::resizableSD ? std::min(Preferences::hudScale / 100.0, hudScaleLimit(frameWidth, frameHeight)) : 1.0;
    canvasScale = canvasScaleX = canvasScaleY = 1.0;
    if (scale > 1.0) {
        canvasWidth = std::max((int)(frameWidth / scale + 0.5), 765);
        canvasHeight = std::max((int)(frameHeight / scale + 0.5), 503);
        canvasScale = scale;
        canvasScaleX = (double)frameWidth / canvasWidth;
        canvasScaleY = (double)frameHeight / canvasHeight;
    }
    platform::Scaling::fillWindow(hudScaled());
}

// The edges are rounded, not the length, so that what meets on the canvas meets in the window.
int GameShell::windowX(int x) { return hudScaled() ? (int)std::floor(x * canvasScaleX + 0.5) : jvm::d2i(x * canvasScale + subpixelX); }

int GameShell::windowY(int y) { return hudScaled() ? (int)std::floor(y * canvasScaleY + 0.5) : jvm::d2i(y * canvasScale + subpixelY); }

int GameShell::windowWidth(int x, int width) { return hudScaled() ? windowX(x + width) - windowX(x) : windowX(width); }

int GameShell::windowHeight(int y, int height) { return hudScaled() ? windowY(y + height) - windowY(y) : windowY(height); }

void GameShell::updateCanvasSize() {
    jvm::Ref<jext::java_awt_Container> container;
    if (fullScreenFrame != nullptr) {
        container = fullScreenFrame;
    } else if (frame == nullptr) {
        container = signLink->applet;
    } else {
        container = frame;
    }
    frameWidth = container->getSize()->width;
    frameHeight = container->getSize()->height;
    jvm::Ref<jext::java_awt_Insets> insets;
    if (static_cast<const jvm::JObject*>(container.get()) == static_cast<const jvm::JObject*>(frame.get())) {
        insets = frame->getInsets();
        frameHeight -= insets->bottom + insets->top;
        frameWidth -= insets->right + insets->left;
    }
    if (DisplayMode::getWindowMode() >= 2) {
        canvasWidth = frameWidth;
        leftMargin = 0;
        topMargin = 0;
        canvasHeight = frameHeight;
    } else {
        topMargin = 0;
        leftMargin = (frameWidth - 765) / 2;
        canvasHeight = 503;
        canvasWidth = 765;
    }
    fitCanvas(DisplayMode::getWindowMode());
    if (GlRenderer::enabled) {
        GlRenderer::setCanvasSize(canvasWidth, canvasHeight);
    }
    canvas->setSize(canvasWidth, canvasHeight);
    if (static_cast<const jvm::JObject*>(container.get()) == static_cast<const jvm::JObject*>(frame.get())) {
        insets = frame->getInsets();
        canvas->setLocation(insets->left + leftMargin, topMargin + insets->top);
    } else {
        canvas->setLocation(leftMargin, topMargin);
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::layoutTopLevel(true);
    }
    paintFrameLetterbox();
}

void GameShell::paintFrameLetterbox() {
    int top = topMargin;
    int left = leftMargin;
    int bottom = frameHeight - canvasHeight - top;
    int right = frameWidth - left - canvasWidth;
    if (left <= 0 && right <= 0 && top <= 0 && bottom <= 0) {
        return;
    }
    try {
        Ref<jext::java_awt_Container> container;
        if (fullScreenFrame != nullptr) {
            container = fullScreenFrame;
        } else if (frame == nullptr) {
            container = signLink->applet;
        } else {
            container = frame;
        }
        int insetsTop = 0;
        int insetsLeft = 0;
        if (container == frame.get()) {
            Ref<jext::java_awt_Insets> insets = frame->getInsets();
            insetsLeft = insets->left;
            insetsTop = insets->top;
        }
        Ref<jext::java_awt_Graphics> g = container->getGraphics();
        // g.setColor(Color.black): fillRect paints black
        if (left > 0) {
            g->fillRect(insetsLeft, insetsTop, left, frameHeight);
        }
        if (top > 0) {
            g->fillRect(insetsLeft, insetsTop, frameWidth, top);
        }
        if (right > 0) {
            g->fillRect(insetsLeft + frameWidth - right, insetsTop, right, frameHeight);
        }
        if (bottom > 0) {
            g->fillRect(insetsLeft, insetsTop + frameHeight - bottom, frameWidth, bottom);
        }
    } catch (const jvm::Exception& ex) {
    }
}

void GameShell::focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    focusIn = false;
}

void GameShell::windowClosing(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
    destroy();
}

void GameShell::windowIconified(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

void GameShell::windowDeactivated(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

jvm::Ref<jext::java_applet_AppletContext> GameShell::getAppletContext() {
    // Applet only: the application (frame != null) has none.
    return nullptr;
}

void GameShell::focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    focusIn = true;
    fullRedraw = true;
}

void GameShell::windowClosed(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

bool GameShell::isHostnameValid() {
    return true;
}

void GameShell::addCanvas() {
    JSYNCHRONIZED(monitor);
    if (canvas != nullptr) {
        canvas->removeFocusListener(Ref<jext::java_awt_event_FocusListener>(this));
        canvas->getParent()->remove(canvas);
    }
    Ref<jext::java_awt_Container> container;
    if (fullScreenFrame != nullptr) {
        container = fullScreenFrame;
    } else if (frame == nullptr) {
        container = signLink->applet;
    } else {
        container = frame;
    }
    container->setLayout(nullptr);
    canvas = jnew<GameCanvas>(Ref<jext::java_awt_Component>(this));
    container->add(canvas);
    canvas->setSize(canvasWidth, canvasHeight);
    canvas->setVisible(true);
    if (container == frame.get()) {
        Ref<jext::java_awt_Insets> insets = frame->getInsets();
        canvas->setLocation(leftMargin + insets->left, insets->top + topMargin);
    } else {
        canvas->setLocation(leftMargin, topMargin);
    }
    canvas->addFocusListener(Ref<jext::java_awt_event_FocusListener>(this));
    canvas->requestFocus();
    focusIn = true;
    fullRedraw = true;
    focus = true;
    replaceCanvas = false;
    lastCanvasReplace = MonotonicClock::currentTimeMillis();
}

void GameShell::destroy() {
    if (static_cast<const jvm::JObject*>(instance.get()) == static_cast<const jvm::JObject*>(this) && !shutdown_) {
        killTime = MonotonicClock::currentTimeMillis();
        ThreadUtils::sleep(INT64_C(5000));
        signLink2 = nullptr;
        shutdown(false);
    }
}

void GameShell::update(jvm::Ref<jext::java_awt_Graphics> graphics) {
    paint(graphics);
}

void GameShell::error(jvm::String error) {
    if (error_) {
        return;
    }
    error_ = true;
    jvm::println("error_game_" + error);
    // Java then shows error_game_<error>.ws through the applet context; the application has none.
}

jvm::Ref<jext::java_net_URL> GameShell::getDocumentBase() {
    return nullptr;
}

void GameShell::paint(jvm::Ref<jext::java_awt_Graphics> graphics) {
    JSYNCHRONIZED(monitor);
    if ((static_cast<const jvm::JObject*>(instance.get()) != static_cast<const jvm::JObject*>(this)) || shutdown_) {
        return;
    }
    fullRedraw = true;
    if (isJava5OrLater && !GlRenderer::enabled && MonotonicClock::currentTimeMillis() - lastCanvasReplace > INT64_C(1000)) {
        jvm::Ref<jext::java_awt_Rectangle> clipBounds = graphics->getClipBounds();
        if ((clipBounds == nullptr) || (clipBounds->width >= frameWidth && GameShell::frameHeight <= clipBounds->height)) {
            replaceCanvas = true;
        }
    }
}

void GameShell::windowDeiconified(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

void GameShell::shutdown(bool clean) {
    {
        JSYNCHRONIZED(monitor);
        if (shutdown_) {
            return;
        }
        shutdown_ = true;
    }
    if (signLink->applet != nullptr) {
        signLink->applet->destroy();
    }
    try {
        mainQuit();
    } catch (const jvm::Exception& ex) {
    }
    if (canvas != nullptr) {
        try {
            canvas->removeFocusListener(Ref<jext::java_awt_event_FocusListener>(this));
            canvas->getParent()->remove(canvas);
        } catch (const jvm::Exception& ex) {
        }
    }
    if (signLink != nullptr) {
        try {
            signLink->stop();
        } catch (const jvm::Exception& ex) {
        }
    }
    reset();
    if (frame != nullptr) {
        platform::exit(0);
    }
    jvm::println("Shutdown complete - clean:" + jvm::str(clean));
}

void GameShell::windowActivated(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

void GameShell::mainLoopWrapper() {
    {
        JSYNCHRONIZED(monitor);
        focus = focusIn;
    }
    setWindowTitle();
    mainLoop();
}

jvm::Ref<jext::java_awt_GraphicsDevice> GameShell::getCurrentDevice() {
    // Java: the GraphicsDevice the frame is on. Only used for its display mode (configureTargetFPS)
    // and HiDPI scale (mainRedrawWrapper), which the platform layer answers directly.
    return nullptr;
}

void GameShell::mainRedrawWrapper() {
    PortMenu::frame();  // not in Java
    TextureDetail::frame();
    int64_t now = jvm::currentTimeMillis();
    if (now - lastFpsUpdate > INT64_C(1000)) {
        lastFps[lastFpsIndex++] = 1000000000.0 / (double)renderDelta;
        double total = 0.0;
        for (int i = 0; i < lastFps.length(); ++i) {
            total += lastFps[i];
        }
        if (lastFpsIndex >= 5) {
            lastFpsIndex = 0;
        }
        framesPerSecond = std::ceil(total / 5);
        lastFpsUpdate = now;
    }
    if (partialRedraws++ > 50) {
        fullRedraw = true;
        partialRedraws -= 50;
        canvas->setSize(canvasWidth, canvasHeight);
        canvas->setVisible(true);
        // Java: canvasScale = the device's default transform scale (HiDPI). Here it is the HUD's (fitCanvas).
        if (frame != nullptr && fullScreenFrame == nullptr) {
            Ref<jext::java_awt_Insets> insets = frame->getInsets();
            canvas->setLocation(insets->left + leftMargin, topMargin + insets->top);
        } else {
            canvas->setLocation(leftMargin, topMargin);
        }
    }
    mainRedraw();
}

jvm::Ref<jext::java_net_URL> GameShell::getCodeBase() {
    return nullptr;
}

double GameShell::calcUpdateDelta(double value) {
    return value / 1.0E9 * (double)updateDelta * value;
}

double GameShell::calcRenderDelta(double value) {
    return value / 1.0E9 * (double)renderDelta * value;
}

void GameShell::mainInputLoop() {
    PadControls::frame((double)renderDelta / 1.0E9);  // not in Java
    if (Keyboard::pressedKeys[Keyboard::KEY_UP] || Keyboard::pressedKeys[Keyboard::KEY_DOWN] || Keyboard::pressedKeys[Keyboard::KEY_LEFT] || Keyboard::pressedKeys[Keyboard::KEY_RIGHT]) {
        double vertical = calcRenderDelta(18.0);
        if (Keyboard::pressedKeys[Keyboard::KEY_UP]) {
            Camera::pitchTarget += vertical;
        } else if (Keyboard::pressedKeys[Keyboard::KEY_DOWN]) {
            Camera::pitchTarget -= vertical;
        }
        double horizontal = calcRenderDelta(24.0);
        if (Keyboard::pressedKeys[Keyboard::KEY_LEFT]) {
            Camera::yawTarget -= horizontal;
        } else if (Keyboard::pressedKeys[Keyboard::KEY_RIGHT]) {
            Camera::yawTarget += horizontal;
        }
        Camera::clampCameraAngle();
    }
}

void GameShell::run() {
    try {
        if (!SignLink::javaVendor.empty()) {
            jvm::String javaVendor = jvm::toLowerCase(SignLink::javaVendor);
            if (jvm::contains(javaVendor, "sun") || jvm::contains(javaVendor, "apple")) {
                jvm::String javaVersion = SignLink::javaVersion;
                if (javaVersion == "1.1" || jvm::startsWith(javaVersion, "1.1.") || javaVersion == "1.2" || jvm::startsWith(javaVersion, "1.2.")) {
                    error("wrongjava");
                    return;
                }
                minimumDelay = 5;
            } else if (jvm::contains(javaVendor, "ibm") && (SignLink::javaVersion.empty() || SignLink::javaVersion == "1.4.2")) {
                error("wrongjava");
                return;
            }
        }
        int i;
        if (!SignLink::javaVersion.empty() && jvm::startsWith(SignLink::javaVersion, "1.")) {
            i = 2;
            int minorVersion = 0;
            while (i < (int)SignLink::javaVersion.length()) {
                uint16_t c = jvm::charAt(SignLink::javaVersion, i);
                if (c < '0' || c > '9') {
                    break;
                }
                minorVersion = minorVersion * 10 + c - '0';
                i++;
            }
            if (minorVersion >= 5) {
                isJava5OrLater = true;
            }
        }
        if (signLink->applet != nullptr) {
            // Java: SignLink.setFocusCycleRoot.invoke(applet, TRUE) (applet only)
        }
        getMaxMemory();
        addCanvas();
        SoftwareRaster::frameBuffer = FrameBuffer::create(canvasHeight, canvasWidth, Ref<jext::java_awt_Component>(canvas));
        mainInit();
        timer = Timer::create();

        int64_t lastUpdateTime = 0;
        int64_t lastDrawTime = 0;
        int64_t nextUpdate = 0;
        while (killTime == INT64_C(0)) {
            if (GameShell::killTime > MonotonicClock::currentTimeMillis()) {
                break;
            }

            int64_t currentTime = jvm::nanoTime();

            updateDelta = currentTime - lastUpdateTime;
            renderDelta = currentTime - lastDrawTime;

            nextUpdate = std::min<int64_t>(FIXED_UPDATE_RATE_NS - updateDelta, VARIABLE_RENDER_RATE_NS - renderDelta);
            // Convert from ns to ms
            nextUpdate /= 1000000;
            ThreadUtils::sleep(nextUpdate);

            // Game update
            if (updateDelta >= FIXED_UPDATE_RATE_NS) {
                logicCycles = timer->count(minimumDelay, jvm::d2i(FIXED_UPDATE_RATE));
                for (int cycle = 0; cycle < logicCycles; ++cycle) {
                    mainLoopWrapper();
                }
                lastUpdateTime = currentTime;
                flush(signLink, Ref<jvm::JObject>(canvas));
            }

            // Render update
            if (renderDelta >= VARIABLE_RENDER_RATE_NS) {
                const int64_t sinceDue = renderDelta;
                // Not in Java, where the two are the same: what moves with the frame's time needs the real
                // one, since the last frame was drawn rather than since it was due (see below).
                static int64_t lastFrameTime = lastDrawTime;
                renderDelta = currentTime - lastFrameTime;
                lastFrameTime = currentTime;
                mainInputLoop();
                mainRedrawWrapper();
                // Java: lastDrawTime = currentTime, which starts each frame's wait from however late the
                // last one was, so the rate fell short of the limit and wandered. A late frame now
                // shortens the next wait, unless it is so late that there is nothing to catch up with.
                lastDrawTime = sinceDue < 2 * VARIABLE_RENDER_RATE_NS ? lastDrawTime + VARIABLE_RENDER_RATE_NS : currentTime;
                jext::java_lang_Thread::yield_();
            }
        }
    } catch (const jvm::Exception& ex) {
        TracingException::report(nullptr, ex);
        error("crash");
    }
    shutdown(true);
}

jvm::String GameShell::getParameter(jvm::String name) {
    // Applet parameters; the application has none (Java returns null).
    return jvm::String();
}

void GameShell::stop() {
    if (static_cast<const jvm::JObject*>(instance.get()) == static_cast<const jvm::JObject*>(this) && !shutdown_) {
        killTime = MonotonicClock::currentTimeMillis() + INT64_C(4000);
    }
}

void GameShell::startApplication(int cacheId, jvm::String cacheSubDir) {
    try {
        leftMargin = 0;
        clientBuild = 530;
        frameWidth = 1024;
        frameHeight = 768;
        canvasWidth = frameWidth;
        canvasHeight = frameHeight;
        topMargin = 0;
        instance = Ref<GameShell>(this);
        frame = jnew<jext::java_awt_Frame>();
        frame->setTitle("Jagex");
        frame->setResizable(true);
        frame->addWindowListener(Ref<jext::java_awt_event_WindowListener>(this));
        frame->setVisible(true);
        // frame.setBackground(Color.black): the window starts black
        frame->toFront();
        frame->setIconImage(ICON, ICON_WIDTH, ICON_HEIGHT);  // saradomin.png
        Ref<jext::java_awt_Insets> insets = frame->getInsets();
        frame->setSize(insets->left + frameWidth + insets->right, insets->top + frameHeight + insets->bottom);
        configureTargetFPS();
        signLink2 = signLink = jnew<SignLink>(Ref<jext::java_applet_Applet>(), cacheId, cacheSubDir, 28);
        Ref<PrivilegedRequest> request = signLink->startThread(1, Ref<jext::java_lang_Runnable>(this));
        while (request->status == 0) {
            ThreadUtils::sleep(INT64_C(10));
        }
        thread = jvm::jcast<jext::java_lang_Thread>(request->result);
    } catch (const jvm::Exception& ex) {
        TracingException::report(nullptr, ex);
    }
}

void GameShell::setWindowTitle() {
    jvm::String modeString = "2009Scape [Test]";
    if (GlobalJsonConfig::instance != nullptr) {
        const jvm::String& ipManagement = GlobalJsonConfig::instance->ip_management;
        if (ipManagement == "play.2009scape.org") {
            modeString = "2009Scape [Live]";
        } else if (ipManagement == "test.2009scape.org") {
            modeString = "2009Scape [Test]";
        } else {
            modeString = "2009Scape [Local]";
        }
    }
    if (PlayerList::self != nullptr) {
        Ref<JagString> name = PlayerList::self->username;
        if (name != nullptr)
            modeString += " - " + name->toString();
        else modeString += " - At Login";
    }
    if (frame != nullptr)
        frame->setTitle(modeString);
}

void GameShell::configureTargetFPS() {
    int targetFps = 0;
    jvm::String clientFps;
    if (jvm::getProperty("clientFps", clientFps)) {
        targetFps = jvm::parseInt(clientFps); // if invalid number, we're happy to get the exception
    }
    if (targetFps == 0) {
        targetFps = Preferences::frameLimit;  // not in Java: the port menu's
    }
    if (targetFps == 0) {
        targetFps = displayFps();
    }
    setFpsTarget(targetFps);
}

int GameShell::displayFps() {
    int rate = platform::displayRefreshRate();
    // java.awt.DisplayMode.REFRESH_RATE_UNKNOWN: just assume 60hz and call it a day.
    return rate == 0 ? 60 : rate;
}

void GameShell::windowOpened(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

void GameShell::start() {
    if (static_cast<const jvm::JObject*>(instance.get()) == static_cast<const jvm::JObject*>(this) && !shutdown_) {
        killTime = INT64_C(0);
    }
}

void GameShell::startApplet(int cacheId) {
    // The port runs as an application only (PORTING_PLAN.md: no applet host).
    error("crash");
}

// static initializers, in Java's textual order
void GameShell::clinit() {
    logicTimes = jvm::JArray<int64_t>(32);
    redrawTimes = jvm::JArray<int64_t>(32);
    VARIABLE_RENDER_RATE_NS = jvm::d2l((VARIABLE_RENDER_RATE * 1000000.0));
}

} // namespace rt4
