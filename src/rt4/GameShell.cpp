// rt4/GameShell.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GameShell.h"

#include <cmath>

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
#include "rt4/PrivilegedRequest.h"
#include "rt4/SignLink.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/ThreadUtils.h"
#include "rt4/Timer.h"
#include "rt4/TracingException.h"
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
    RT4_NOT_PORTED("GameShell.flush(SignLink, Object)");
    /* Java:
    {
        if (signLink.eventQueue == null) {
            return;
        }

        for (int i = 0; i < 50 && signLink.eventQueue.peekEvent() != null; i++) {
            ThreadUtils.sleep(1L);
        }
        if (source != null) {
            signLink.eventQueue.postEvent(new ActionEvent(source, 1001, "dummy"));
        }
    }
    */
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
    RT4_NOT_PORTED("GameShell.paintFrameLetterbox()");
    /* Java:
    {
        int top = topMargin;
        int left = leftMargin;
        int bottom = frameHeight - canvasHeight - top;
        int right = frameWidth - left - canvasWidth;
        if (left <= 0 && right <= 0 && top <= 0 && bottom <= 0) {
            return;
        }
        try {
            Container container;
            if (fullScreenFrame != null) {
                container = fullScreenFrame;
            } else if (frame == null) {
                container = signLink.applet;
            } else {
                container = frame;
            }
            int insetsTop = 0;
            int insetsLeft = 0;
            if (frame == container) {
                Insets insets = frame.getInsets();
                insetsLeft = insets.left;
                insetsTop = insets.top;
            }
            Graphics g = container.getGraphics();
            g.setColor(Color.black);
            if (left > 0) {
                g.fillRect(insetsLeft, insetsTop, left, frameHeight);
            }
            if (top > 0) {
                g.fillRect(insetsLeft, insetsTop, frameWidth, top);
            }
            if (right > 0) {
                g.fillRect(insetsLeft + frameWidth - right, insetsTop, right, frameHeight);
            }
            if (bottom > 0) {
                g.fillRect(insetsLeft, insetsTop + frameHeight - bottom, frameWidth, bottom);
            }
        } catch (Exception ex) {
        }
    }
    */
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
    RT4_NOT_PORTED("GameShell.getAppletContext()");
    /* Java:
    {
        if (frame == null) {
            return signLink == null || signLink.applet == this ? super.getAppletContext() : signLink.applet.getAppletContext();
        } else {
            return null;
        }
    }
    */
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
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("GameShell.addCanvas()");
    /* Java:
    {
        if (canvas != null) {
            canvas.removeFocusListener(this);
            canvas.getParent().remove(canvas);
        }
        Container container;
        if (fullScreenFrame != null) {
            container = fullScreenFrame;
        } else if (frame == null) {
            container = signLink.applet;
        } else {
            container = frame;
        }
        container.setLayout(null);
        canvas = new GameCanvas(this);
        container.add(canvas);
        canvas.setSize(canvasWidth, canvasHeight);
        canvas.setVisible(true);
        if (container == frame) {
            Insets insets = frame.getInsets();
            canvas.setLocation(leftMargin + insets.left, insets.top + topMargin);
        } else {
            canvas.setLocation(leftMargin, topMargin);
        }
        canvas.addFocusListener(this);
        canvas.requestFocus();
        focusIn = true;
        fullRedraw = true;
        focus = true;
        replaceCanvas = false;
        lastCanvasReplace = MonotonicClock.currentTimeMillis();
    }
    */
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
    RT4_NOT_PORTED("GameShell.error(String)");
    /* Java:
    {
        if (this.error) {
            return;
        }
        this.error = true;
        System.out.println("error_game_" + error);
        try {
            this.getAppletContext().showDocument(new URL(this.getCodeBase(), "error_game_" + error + ".ws"), "_top");
        } catch (Exception ex) {
        }
    }
    */
}

// client!rc.getDocumentBase ()Ljava/net/URL;
jvm::Ref<jext::java_net_URL> GameShell::getDocumentBase() {
    RT4_NOT_PORTED("GameShell.getDocumentBase()");
    /* Java:
    {
        if (frame == null) {
            return signLink == null || signLink.applet == this ? super.getDocumentBase() : signLink.applet.getDocumentBase();
        } else {
            return null;
        }
    }
    */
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
    RT4_NOT_PORTED("GameShell.shutdown(boolean)");
    /* Java:
    {
        synchronized (this) {
            if (shutdown) {
                return;
            }
            shutdown = true;
        }
        if (signLink.applet != null) {
            signLink.applet.destroy();
        }
        try {
            this.mainQuit();
        } catch (Exception ex) {
        }
        if (canvas != null) {
            try {
                canvas.removeFocusListener(this);
                canvas.getParent().remove(canvas);
            } catch (Exception ex) {
            }
        }
        if (signLink != null) {
            try {
                signLink.stop();
            } catch (Exception ex) {
            }
        }
        this.reset();
        if (frame != null) {
            try {
                System.exit(0);
            } catch (Throwable ex) {
            }
        }
        System.out.println("Shutdown complete - clean:" + clean);
    }
    */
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
    RT4_NOT_PORTED("GameShell.getCurrentDevice()");
    /* Java:
    {
        GraphicsConfiguration config = frame.getGraphicsConfiguration();
        GraphicsDevice myScreen = config.getDevice();
        GraphicsEnvironment env = GraphicsEnvironment.getLocalGraphicsEnvironment();
        GraphicsDevice[] allScreens = env.getScreenDevices();
        for (int i = 0; i < allScreens.length; i++) {
            if (allScreens[i].equals(myScreen)) {
                return allScreens[i];
            }
        }
        return null;
    }
    */
}

// client!rc.e (I)V
void GameShell::mainRedrawWrapper() {
    RT4_NOT_PORTED("GameShell.mainRedrawWrapper()");
    /* Java:
    {
        long now = System.currentTimeMillis();
        if (now - lastFpsUpdate > 1000) {
            lastFps[lastFpsIndex++] = 1_000_000_000.0d / (double) renderDelta;
            double total = 0.0d;
            for (int i = 0; i < lastFps.length; ++i) {
                total += lastFps[i];
            }
            if (lastFpsIndex >= 5) {
                lastFpsIndex = 0;
            }
            framesPerSecond = Math.ceil(total / 5);
            lastFpsUpdate = now;
        }

        if (partialRedraws++ > 50) {
            fullRedraw = true;
            partialRedraws -= 50;
            canvas.setSize(canvasWidth, canvasHeight);
            canvas.setVisible(true);
            canvasScale = getCurrentDevice().getDefaultConfiguration().getDefaultTransform().getScaleX();
            if (frame != null && fullScreenFrame == null) {
                Insets insets = frame.getInsets();
                canvas.setLocation(insets.left + leftMargin, topMargin + insets.top);
            } else {
                canvas.setLocation(leftMargin, topMargin);
            }
        }
        this.mainRedraw();
    }
    */
}

// client!rc.getCodeBase ()Ljava/net/URL;
jvm::Ref<jext::java_net_URL> GameShell::getCodeBase() {
    RT4_NOT_PORTED("GameShell.getCodeBase()");
    /* Java:
    {
        if (frame == null) {
            return signLink == null || signLink.applet == this ? super.getCodeBase() : signLink.applet.getCodeBase();
        } else {
            return null;
        }
    }
    */
}

jdouble GameShell::calcUpdateDelta(jdouble value) {
    return value / 1.0E9 * (jdouble)GameShell::updateDelta * value;
}

jdouble GameShell::calcRenderDelta(jdouble value) {
    return value / 1.0E9 * (jdouble)GameShell::renderDelta * value;
}

void GameShell::mainInputLoop() {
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
    RT4_NOT_PORTED("GameShell.run()");
    /* Java:
    {
        try {
            if (SignLink.javaVendor != null) {
                String javaVendor = SignLink.javaVendor.toLowerCase();
                if (javaVendor.contains("sun") || javaVendor.contains("apple")) {
                    String javaVersion = SignLink.javaVersion;
                    if (javaVersion.equals("1.1") || javaVersion.startsWith("1.1.") || javaVersion.equals("1.2") || javaVersion.startsWith("1.2.")) {
                        this.error("wrongjava");
                        return;
                    }
                    minimumDelay = 5;
                } else if (javaVendor.contains("ibm") && (SignLink.javaVersion == null || SignLink.javaVersion.equals("1.4.2"))) {
                    this.error("wrongjava");
                    return;
                }
            }
            int i;
            if (SignLink.javaVersion != null && SignLink.javaVersion.startsWith("1.")) {
                i = 2;
                int minorVersion = 0;
                while (i < SignLink.javaVersion.length()) {
                    char c = SignLink.javaVersion.charAt(i);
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
            if (signLink.applet != null) {
                Method setFocusCycleRoot = SignLink.setFocusCycleRoot;
                if (setFocusCycleRoot != null) {
                    try {
                        setFocusCycleRoot.invoke(signLink.applet, Boolean.TRUE);
                    } catch (Throwable ex) {
                    }
                }
            }
            getMaxMemory();
            this.addCanvas();
            SoftwareRaster.frameBuffer = FrameBuffer.create(canvasHeight, canvasWidth, canvas);
            this.mainInit();
            timer = Timer.create();

            long lastUpdateTime = 0;
            long lastDrawTime = 0;
            long nextUpdate = 0;
            while (killTime == 0L) {
                if (GameShell.killTime > MonotonicClock.currentTimeMillis()) {
                    break;
                }

                long currentTime = System.nanoTime();

                updateDelta = currentTime - lastUpdateTime;
                renderDelta = currentTime - lastDrawTime;

                nextUpdate = Math.min(FIXED_UPDATE_RATE_NS - updateDelta, VARIABLE_RENDER_RATE_NS - renderDelta);
                // Convert from ns to ms
                nextUpdate /= 1_000_000;
                ThreadUtils.sleep(nextUpdate);

                // Game update
                if (updateDelta >= FIXED_UPDATE_RATE_NS) {
                    logicCycles = timer.count(minimumDelay, (int) FIXED_UPDATE_RATE);
                    for (int cycle = 0; cycle < logicCycles; ++cycle) {
                        this.mainLoopWrapper();
                    }
                    lastUpdateTime = currentTime;
                    flush(signLink, canvas);
                }

                // Render update
                if (renderDelta >= VARIABLE_RENDER_RATE_NS) {
                    this.mainInputLoop();
                    this.mainRedrawWrapper();
                    lastDrawTime = currentTime;
                    Thread.yield();
                }
            }
        } catch (Exception ex) {
            TracingException.report(null, ex);
            this.error("crash");
        }
        this.shutdown(true);
    }
    */
}

// client!rc.getParameter (Ljava/lang/String;)Ljava/lang/String;
jvm::String GameShell::getParameter(jvm::String name) {
    RT4_NOT_PORTED("GameShell.getParameter(String)");
    /* Java:
    {
        if (frame == null) {
            return signLink == null || signLink.applet == this ? super.getParameter(name) : signLink.applet.getParameter(name);
        } else {
            return null;
        }
    }
    */
}

// client!rc.stop ()V
void GameShell::stop() {
    if (static_cast<const jvm::JObject*>(GameShell::instance.get()) == static_cast<const jvm::JObject*>(this) && !GameShell::shutdown_) {
        GameShell::killTime = MonotonicClock::currentTimeMillis() + INT64_C(4000);
    }
}

// client!rc.a (IIZILjava/lang/String;III)V
void GameShell::startApplication(jint cacheId, jvm::String cacheSubDir) {
    RT4_NOT_PORTED("GameShell.startApplication(int, String)");
    /* Java:
    {
        try {
            leftMargin = 0;
            clientBuild = 530;
            frameWidth = 1024;
            frameHeight = 768;
            canvasWidth = frameWidth;
            canvasHeight = frameHeight;
            topMargin = 0;
            instance = this;
            frame = new Frame();
            frame.setTitle("Jagex");
            frame.setResizable(true);
            frame.addWindowListener(this);
            frame.setVisible(true);
            frame.setBackground(Color.black);
            frame.toFront();
                        frame.setIconImage(new javax.swing.ImageIcon(getClass().getResource("/saradomin.png")).getImage());
            Insets insets = frame.getInsets();
            frame.setSize(insets.left + frameWidth + insets.right, insets.top + frameHeight + insets.bottom);
                        configureTargetFPS();
            signLink2 = signLink = new SignLink(null, cacheId, cacheSubDir, 28);
            PrivilegedRequest request = signLink.startThread(1, this);
            while (request.status == 0) {
                ThreadUtils.sleep(10L);
            }
            thread = (Thread) request.result;
        } catch (Exception ex) {
            TracingException.report(null, ex);
        }
    }
    */
}

void GameShell::setWindowTitle() {
    RT4_NOT_PORTED("GameShell.setWindowTitle()");
    /* Java:
    {
        String modeString = "2009Scape [Test]";
        if (GlobalJsonConfig.instance != null) {
            switch (GlobalJsonConfig.instance.ip_management) {
                case "play.2009scape.org":
                    modeString = "2009Scape [Live]";
                    break;
                case "test.2009scape.org":
                    modeString = "2009Scape [Test]";
                    break;
                default:
                    modeString = "2009Scape [Local]";
                    break;
            }
        }
        if (PlayerList.self != null) {
            JagString name = PlayerList.self.username;
            if (name != null)
                modeString += " - " + name.toString();
            else modeString += " - At Login";
        }
        if (frame != null)
            frame.setTitle(modeString);
    }
    */
}

void GameShell::configureTargetFPS() {
    RT4_NOT_PORTED("GameShell.configureTargetFPS()");
    /* Java:
    {
        int targetFps = 0;
        String clientFps = System.getProperty("clientFps");
        if (clientFps != null) {
            targetFps = Integer.parseInt(clientFps); //if invalid number, we're happy to get the exception
    }
    if (targetFps == 0) {
            targetFps = getCurrentDevice().getDisplayMode().getRefreshRate();
            if (targetFps == java.awt.DisplayMode.REFRESH_RATE_UNKNOWN) {
                targetFps = 60; //just assume 60hz and call it a day.
            }
        }
        GameShell.setFpsTarget(targetFps);
    }
    */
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
    RT4_NOT_PORTED("GameShell.startApplet(int)");
    /* Java:
    {
        try {
            if (instance != null) {
                instances++;
                if (instances >= 3) {
                    this.error("alreadyloaded");
                    return;
                }
                this.getAppletContext().showDocument(this.getDocumentBase(), "_self");
                return;
            }
            instance = this;
            topMargin = 0;
            clientBuild = 1530;
            canvasWidth = 765;
            frameWidth = 765;
            leftMargin = 0;
            canvasHeight = 503;
            frameHeight = 503;
            String openWindowJavaScriptStr = this.getParameter("openwinjs");
            openWindowJavaScript = openWindowJavaScriptStr != null && openWindowJavaScriptStr.equals("1");
            if (signLink == null) {
                signLink2 = signLink = new SignLink(this, cacheId, null, 0);
            }
            PrivilegedRequest request = signLink.startThread(1, this);
            while (request.status == 0) {
                ThreadUtils.sleep(10L);
            }
            thread = (Thread) request.result;
        } catch (Exception ex) {
            TracingException.report(null, ex);
            this.error("crash");
        }
    }
    */
}

// static initializers, in Java's textual order
void GameShell::clinit() {
    logicTimes = jvm::JArray<jlong>(32);
    redrawTimes = jvm::JArray<jlong>(32);
    VARIABLE_RENDER_RATE_NS = jvm::d2l((GameShell::VARIABLE_RENDER_RATE * 1000000.0));
}


} // namespace rt4
