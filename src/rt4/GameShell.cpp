// rt4/GameShell.java -> C++11. Hand-ported.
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

// ---- GameShell -------------------------------------------------------------

jvm::JArray<jlong> GameShell::logicTimes;
jvm::JArray<jlong> GameShell::redrawTimes;
jvm::Ref<SignLink> GameShell::signLink;
jvm::Ref<jext::java_awt_Frame> GameShell::frame;
std::atomic<jboolean> GameShell::focusIn(true);
std::atomic<jboolean> GameShell::fullRedraw(true);
jvm::Ref<jext::java_awt_Canvas> GameShell::canvas;
jvm::Ref<jext::java_awt_Frame> GameShell::fullScreenFrame;
jint GameShell::canvasWidth;
jint GameShell::canvasHeight;
jint GameShell::leftMargin = 0;
jint GameShell::topMargin = 0;
jboolean GameShell::focus;
std::atomic<jboolean> GameShell::replaceCanvas(false);
std::atomic<jlong> GameShell::lastCanvasReplace(INT64_C(0));
jvm::Ref<GameShell> GameShell::instance;
jboolean GameShell::shutdown_ = false;
jint GameShell::logicTimePointer;
jint GameShell::frameHeight;
jint GameShell::clientBuild;
jint GameShell::frameWidth;
jboolean GameShell::isJava5OrLater = false;
jint GameShell::minimumDelay = 1;
jdouble GameShell::VARIABLE_RENDER_RATE = 20.0;
jlong GameShell::VARIABLE_RENDER_RATE_NS;
constexpr jdouble GameShell::FIXED_UPDATE_RATE;
constexpr jlong GameShell::FIXED_UPDATE_RATE_NS;
jvm::Ref<jext::java_lang_Thread> GameShell::thread;
jlong GameShell::killTime = INT64_C(0);
jboolean GameShell::openWindowJavaScript;
jint GameShell::instances = 0;
jvm::Ref<Timer> GameShell::timer;
jint GameShell::logicCycles;
jint GameShell::redrawTimePointer;
jint GameShell::partialRedraws = 500;
jdouble GameShell::framesPerSecond = 0.0;
jint GameShell::maxMemory = 64;
jvm::Ref<SignLink> GameShell::signLink2;
jdouble GameShell::canvasScale = 1.0;
jdouble GameShell::subpixelX = 0.5;
jdouble GameShell::subpixelY = 0.5;
jdouble GameShell::canvasScaleX = 1.0;
jdouble GameShell::canvasScaleY = 1.0;
jlong GameShell::updateDelta = INT64_C(0);
jlong GameShell::renderDelta = INT64_C(0);

GameShell::GameShell() {
    this->lastFps = jvm::JArray<jdouble>(5);  // field initializer
}

GameShell::~GameShell() {
}

// client!rc.providesignlink (Lsignlink!ll;)V
void GameShell::providesignlink(jvm::Ref<SignLink> signLink) {
    GameShell::signLink = signLink;
    GameShell::signLink2 = signLink;
}

// client!sd.e (I)V
void GameShell::getMaxMemory() {
    GameShell::maxMemory = (jint)(jvm::runtimeMaxMemory() / INT64_C(1048576)) + 1;
}

// client!la.a (Lsignlink!ll;Ljava/lang/Object;I)V
void GameShell::flush(jvm::Ref<SignLink> signLink, jvm::Ref<jvm::JObject> source) {
    // Java waits for AWT's event queue to drain, then posts a dummy ActionEvent to it. The port has
    // no AWT event queue (signLink.eventQueue is null), which Java also handles by returning here.
    if (signLink->eventQueue == nullptr) {
        return;
    }
}

// client!ta.a (Z)V
void GameShell::resetTimer() {
    GameShell::timer->reset();
    jint i = 0;
    for (i = 0; i < 32; i++) {
        GameShell::redrawTimes[i] = INT64_C(0);
    }
    for (i = 0; i < 32; i++) {
        GameShell::logicTimes[i] = INT64_C(0);
    }
    GameShell::logicCycles = 0;
}

// client!ja.a (II)V
void GameShell::setFpsTarget(jint fps) {
    GameShell::VARIABLE_RENDER_RATE = 1000.0 / (jdouble)fps;
    GameShell::VARIABLE_RENDER_RATE_NS = (jlong)jvm::d2i((GameShell::VARIABLE_RENDER_RATE * 1000000.0));
}

jdouble GameShell::hudScaleLimit(jint width, jint height) { return std::min(width / 765.0, height / 503.0); }

void GameShell::fitCanvas(jint mode) {
    const jdouble scale = mode >= 2 && !DisplayMode::resizableSD ? std::min(Preferences::hudScale / 100.0, hudScaleLimit(frameWidth, frameHeight)) : 1.0;
    canvasScale = canvasScaleX = canvasScaleY = 1.0;
    if (scale > 1.0) {
        canvasWidth = std::max((jint)(frameWidth / scale + 0.5), 765);
        canvasHeight = std::max((jint)(frameHeight / scale + 0.5), 503);
        canvasScale = scale;
        canvasScaleX = (jdouble)frameWidth / canvasWidth;
        canvasScaleY = (jdouble)frameHeight / canvasHeight;
    }
    platform::Scaling::fillWindow(hudScaled());
}

// The edges are rounded, not the length, so that what meets on the canvas meets in the window.
jint GameShell::windowX(jint x) { return hudScaled() ? (jint)std::floor(x * canvasScaleX + 0.5) : jvm::d2i(x * canvasScale + subpixelX); }

jint GameShell::windowY(jint y) { return hudScaled() ? (jint)std::floor(y * canvasScaleY + 0.5) : jvm::d2i(y * canvasScale + subpixelY); }

jint GameShell::windowWidth(jint x, jint width) { return hudScaled() ? windowX(x + width) - windowX(x) : windowX(width); }

jint GameShell::windowHeight(jint y, jint height) { return hudScaled() ? windowY(y + height) - windowY(y) : windowY(height); }

// client!qh.a (Z)V
void GameShell::updateCanvasSize() {
    jvm::Ref<jext::java_awt_Container> container;
    if (GameShell::fullScreenFrame != nullptr) {
        container = GameShell::fullScreenFrame;
    } else if (GameShell::frame == nullptr) {
        container = GameShell::signLink->applet;
    } else {
        container = GameShell::frame;
    }
    GameShell::frameWidth = container->getSize()->width;
    GameShell::frameHeight = container->getSize()->height;
    jvm::Ref<jext::java_awt_Insets> insets;
    if (static_cast<const jvm::JObject*>(container.get()) == static_cast<const jvm::JObject*>(GameShell::frame.get())) {
        insets = GameShell::frame->getInsets();
        GameShell::frameHeight -= insets->bottom + insets->top;
        GameShell::frameWidth -= insets->right + insets->left;
    }
    if (DisplayMode::getWindowMode() >= 2) {
        GameShell::canvasWidth = GameShell::frameWidth;
        GameShell::leftMargin = 0;
        GameShell::topMargin = 0;
        GameShell::canvasHeight = GameShell::frameHeight;
    } else {
        GameShell::topMargin = 0;
        GameShell::leftMargin = (GameShell::frameWidth - 765) / 2;
        GameShell::canvasHeight = 503;
        GameShell::canvasWidth = 765;
    }
    GameShell::fitCanvas(DisplayMode::getWindowMode());
    if (GlRenderer::enabled) {
        GlRenderer::setCanvasSize(GameShell::canvasWidth, GameShell::canvasHeight);
    }
    GameShell::canvas->setSize(GameShell::canvasWidth, GameShell::canvasHeight);
    if (static_cast<const jvm::JObject*>(container.get()) == static_cast<const jvm::JObject*>(GameShell::frame.get())) {
        insets = GameShell::frame->getInsets();
        GameShell::canvas->setLocation(insets->left + GameShell::leftMargin, GameShell::topMargin + insets->top);
    } else {
        GameShell::canvas->setLocation(GameShell::leftMargin, GameShell::topMargin);
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::layoutTopLevel(true);
    }
    GameShell::paintFrameLetterbox();
}

// client!l.b (I)V
void GameShell::paintFrameLetterbox() {
    jint top = topMargin;
    jint left = leftMargin;
    jint bottom = frameHeight - canvasHeight - top;
    jint right = frameWidth - left - canvasWidth;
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
        jint insetsTop = 0;
        jint insetsLeft = 0;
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

// client!rc.focusLost (Ljava/awt/event/FocusEvent;)V
void GameShell::focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    GameShell::focusIn = false;
}

// client!rc.windowClosing (Ljava/awt/event/WindowEvent;)V
void GameShell::windowClosing(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
    this->destroy();
}

// client!rc.windowIconified (Ljava/awt/event/WindowEvent;)V
void GameShell::windowIconified(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

// client!rc.windowDeactivated (Ljava/awt/event/WindowEvent;)V
void GameShell::windowDeactivated(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

// client!rc.getAppletContext ()Ljava/applet/AppletContext;
jvm::Ref<jext::java_applet_AppletContext> GameShell::getAppletContext() {
    // Applet only: the application (frame != null) has none.
    return nullptr;
}

// client!rc.focusGained (Ljava/awt/event/FocusEvent;)V
void GameShell::focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    GameShell::focusIn = true;
    GameShell::fullRedraw = true;
}

// client!rc.windowClosed (Ljava/awt/event/WindowEvent;)V
void GameShell::windowClosed(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

// client!rc.b (I)Z
jboolean GameShell::isHostnameValid() {
    return true;
}

// client!rc.b (B)V
void GameShell::addCanvas() {
    JSYNCHRONIZED(this->monitor);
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

// client!rc.destroy ()V
void GameShell::destroy() {
    if (static_cast<const jvm::JObject*>(GameShell::instance.get()) == static_cast<const jvm::JObject*>(this) && !GameShell::shutdown_) {
        GameShell::killTime = MonotonicClock::currentTimeMillis();
        ThreadUtils::sleep(INT64_C(5000));
        GameShell::signLink2 = nullptr;
        this->shutdown(false);
    }
}

// client!rc.update (Ljava/awt/Graphics;)V
void GameShell::update(jvm::Ref<jext::java_awt_Graphics> graphics) {
    this->paint(graphics);
}

// client!rc.a (Ljava/lang/String;I)V
void GameShell::error(jvm::String error) {
    if (this->error_) {
        return;
    }
    this->error_ = true;
    jvm::println("error_game_" + error);
    // Java then shows error_game_<error>.ws through the applet context; the application has none.
}

// client!rc.getDocumentBase ()Ljava/net/URL;
jvm::Ref<jext::java_net_URL> GameShell::getDocumentBase() {
    return nullptr;
}

// client!rc.paint (Ljava/awt/Graphics;)V
void GameShell::paint(jvm::Ref<jext::java_awt_Graphics> graphics) {
    JSYNCHRONIZED(monitor);
    if ((static_cast<const jvm::JObject*>(GameShell::instance.get()) != static_cast<const jvm::JObject*>(this)) || GameShell::shutdown_) {
        return;
    }
    GameShell::fullRedraw = true;
    if (GameShell::isJava5OrLater && !GlRenderer::enabled && MonotonicClock::currentTimeMillis() - GameShell::lastCanvasReplace > INT64_C(1000)) {
        jvm::Ref<jext::java_awt_Rectangle> clipBounds = graphics->getClipBounds();
        if ((clipBounds == nullptr) || (clipBounds->width >= GameShell::frameWidth && GameShell::frameHeight <= clipBounds->height)) {
            GameShell::replaceCanvas = true;
        }
    }
}

// client!rc.windowDeiconified (Ljava/awt/event/WindowEvent;)V
void GameShell::windowDeiconified(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

// client!rc.a (IZ)V
void GameShell::shutdown(jboolean clean) {
    {
        JSYNCHRONIZED(this->monitor);
        if (shutdown_) {
            return;
        }
        shutdown_ = true;
    }
    if (signLink->applet != nullptr) {
        signLink->applet->destroy();
    }
    try {
        this->mainQuit();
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
    this->reset();
    if (frame != nullptr) {
        platform::exit(0);
    }
    jvm::println("Shutdown complete - clean:" + jvm::str(clean));
}

// client!rc.windowActivated (Ljava/awt/event/WindowEvent;)V
void GameShell::windowActivated(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

// client!rc.b (Z)V
void GameShell::mainLoopWrapper() {
    {
        JSYNCHRONIZED(this->monitor);
        GameShell::focus = GameShell::focusIn;
    }
    this->setWindowTitle();
    this->mainLoop();
}

jvm::Ref<jext::java_awt_GraphicsDevice> GameShell::getCurrentDevice() {
    // Java: the GraphicsDevice the frame is on. Only used for its display mode (configureTargetFPS)
    // and HiDPI scale (mainRedrawWrapper), which the platform layer answers directly.
    return nullptr;
}

// client!rc.e (I)V
void GameShell::mainRedrawWrapper() {
    PortMenu::frame();  // not in Java
    TextureDetail::frame();
    jlong now = jvm::currentTimeMillis();
    if (now - this->lastFpsUpdate > INT64_C(1000)) {
        this->lastFps[this->lastFpsIndex++] = 1000000000.0 / (jdouble)renderDelta;
        jdouble total = 0.0;
        for (jint i = 0; i < this->lastFps.length(); ++i) {
            total += this->lastFps[i];
        }
        if (this->lastFpsIndex >= 5) {
            this->lastFpsIndex = 0;
        }
        framesPerSecond = std::ceil(total / 5);
        this->lastFpsUpdate = now;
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
    this->mainRedraw();
}

// client!rc.getCodeBase ()Ljava/net/URL;
jvm::Ref<jext::java_net_URL> GameShell::getCodeBase() {
    return nullptr;
}

jdouble GameShell::calcUpdateDelta(jdouble value) {
    return value / 1.0E9 * (jdouble)GameShell::updateDelta * value;
}

jdouble GameShell::calcRenderDelta(jdouble value) {
    return value / 1.0E9 * (jdouble)GameShell::renderDelta * value;
}

void GameShell::mainInputLoop() {
    PadControls::frame((jdouble)GameShell::renderDelta / 1.0E9);  // not in Java
    if (Keyboard::pressedKeys[Keyboard::KEY_UP] || Keyboard::pressedKeys[Keyboard::KEY_DOWN] || Keyboard::pressedKeys[Keyboard::KEY_LEFT] || Keyboard::pressedKeys[Keyboard::KEY_RIGHT]) {
        jdouble vertical = this->calcRenderDelta(18.0);
        if (Keyboard::pressedKeys[Keyboard::KEY_UP]) {
            Camera::pitchTarget += vertical;
        } else if (Keyboard::pressedKeys[Keyboard::KEY_DOWN]) {
            Camera::pitchTarget -= vertical;
        }
        jdouble horizontal = this->calcRenderDelta(24.0);
        if (Keyboard::pressedKeys[Keyboard::KEY_LEFT]) {
            Camera::yawTarget -= horizontal;
        } else if (Keyboard::pressedKeys[Keyboard::KEY_RIGHT]) {
            Camera::yawTarget += horizontal;
        }
        Camera::clampCameraAngle();
    }
}

// client!rc.run ()V
void GameShell::run() {
    try {
        if (!SignLink::javaVendor.empty()) {
            jvm::String javaVendor = jvm::toLowerCase(SignLink::javaVendor);
            if (jvm::contains(javaVendor, "sun") || jvm::contains(javaVendor, "apple")) {
                jvm::String javaVersion = SignLink::javaVersion;
                if (javaVersion == "1.1" || jvm::startsWith(javaVersion, "1.1.") || javaVersion == "1.2" || jvm::startsWith(javaVersion, "1.2.")) {
                    this->error("wrongjava");
                    return;
                }
                minimumDelay = 5;
            } else if (jvm::contains(javaVendor, "ibm") && (SignLink::javaVersion.empty() || SignLink::javaVersion == "1.4.2")) {
                this->error("wrongjava");
                return;
            }
        }
        jint i;
        if (!SignLink::javaVersion.empty() && jvm::startsWith(SignLink::javaVersion, "1.")) {
            i = 2;
            jint minorVersion = 0;
            while (i < (jint)SignLink::javaVersion.length()) {
                jchar c = jvm::charAt(SignLink::javaVersion, i);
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
        this->addCanvas();
        SoftwareRaster::frameBuffer = FrameBuffer::create(canvasHeight, canvasWidth, Ref<jext::java_awt_Component>(canvas));
        this->mainInit();
        timer = Timer::create();

        jlong lastUpdateTime = 0;
        jlong lastDrawTime = 0;
        jlong nextUpdate = 0;
        while (killTime == INT64_C(0)) {
            if (GameShell::killTime > MonotonicClock::currentTimeMillis()) {
                break;
            }

            jlong currentTime = jvm::nanoTime();

            updateDelta = currentTime - lastUpdateTime;
            renderDelta = currentTime - lastDrawTime;

            nextUpdate = std::min<jlong>(FIXED_UPDATE_RATE_NS - updateDelta, VARIABLE_RENDER_RATE_NS - renderDelta);
            // Convert from ns to ms
            nextUpdate /= 1000000;
            ThreadUtils::sleep(nextUpdate);

            // Game update
            if (updateDelta >= FIXED_UPDATE_RATE_NS) {
                logicCycles = timer->count(minimumDelay, jvm::d2i(FIXED_UPDATE_RATE));
                for (jint cycle = 0; cycle < logicCycles; ++cycle) {
                    this->mainLoopWrapper();
                }
                lastUpdateTime = currentTime;
                flush(signLink, Ref<jvm::JObject>(canvas));
            }

            // Render update
            if (renderDelta >= VARIABLE_RENDER_RATE_NS) {
                const jlong sinceDue = renderDelta;
                // Not in Java, where the two are the same: what moves with the frame's time needs the real
                // one, since the last frame was drawn rather than since it was due (see below).
                static jlong lastFrameTime = lastDrawTime;
                renderDelta = currentTime - lastFrameTime;
                lastFrameTime = currentTime;
                this->mainInputLoop();
                this->mainRedrawWrapper();
                // Java: lastDrawTime = currentTime, which starts each frame's wait from however late the
                // last one was, so the rate fell short of the limit and wandered. A late frame now
                // shortens the next wait, unless it is so late that there is nothing to catch up with.
                lastDrawTime = sinceDue < 2 * VARIABLE_RENDER_RATE_NS ? lastDrawTime + VARIABLE_RENDER_RATE_NS : currentTime;
                jext::java_lang_Thread::yield_();
            }
        }
    } catch (const jvm::Exception& ex) {
        TracingException::report(nullptr, ex);
        this->error("crash");
    }
    this->shutdown(true);
}

// client!rc.getParameter (Ljava/lang/String;)Ljava/lang/String;
jvm::String GameShell::getParameter(jvm::String name) {
    // Applet parameters; the application has none (Java returns null).
    return jvm::String();
}

// client!rc.stop ()V
void GameShell::stop() {
    if (static_cast<const jvm::JObject*>(GameShell::instance.get()) == static_cast<const jvm::JObject*>(this) && !GameShell::shutdown_) {
        GameShell::killTime = MonotonicClock::currentTimeMillis() + INT64_C(4000);
    }
}

// client!rc.a (IIZILjava/lang/String;III)V
void GameShell::startApplication(jint cacheId, jvm::String cacheSubDir) {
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
        this->configureTargetFPS();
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
    jint targetFps = 0;
    jvm::String clientFps;
    if (jvm::getProperty("clientFps", clientFps)) {
        targetFps = jvm::parseInt(clientFps); // if invalid number, we're happy to get the exception
    }
    if (targetFps == 0) {
        targetFps = Preferences::frameLimit;  // not in Java: the port menu's
    }
    if (targetFps == 0) {
        targetFps = GameShell::displayFps();
    }
    GameShell::setFpsTarget(targetFps);
}

jint GameShell::displayFps() {
    jint rate = platform::displayRefreshRate();
    // java.awt.DisplayMode.REFRESH_RATE_UNKNOWN: just assume 60hz and call it a day.
    return rate == 0 ? 60 : rate;
}

// client!rc.windowOpened (Ljava/awt/event/WindowEvent;)V
void GameShell::windowOpened(jvm::Ref<jext::java_awt_event_WindowEvent> event) {
}

// client!rc.start ()V
void GameShell::start() {
    if (static_cast<const jvm::JObject*>(GameShell::instance.get()) == static_cast<const jvm::JObject*>(this) && !GameShell::shutdown_) {
        GameShell::killTime = INT64_C(0);
    }
}

// client!rc.a (BIIII)V
void GameShell::startApplet(jint cacheId) {
    // The port runs as an application only (PORTING_PLAN.md: no applet host).
    this->error("crash");
}

// static initializers, in Java's textual order
void GameShell::clinit() {
    logicTimes = jvm::JArray<jlong>(32);
    redrawTimes = jvm::JArray<jlong>(32);
    VARIABLE_RENDER_RATE_NS = jvm::d2l((GameShell::VARIABLE_RENDER_RATE * 1000000.0));
}


} // namespace rt4
