#ifndef RT4_GAMESHELL_H
#define RT4_GAMESHELL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class SignLink;
class Timer;

class GameShell : public jext::java_applet_Applet, public jext::java_lang_Runnable, public jext::java_awt_event_FocusListener, public jext::java_awt_event_WindowListener {  // Java abstract class
public:
    static jvm::JArray<int64_t> logicTimes;
    static jvm::JArray<int64_t> redrawTimes;
    static jvm::Ref<SignLink> signLink;
    static jvm::Ref<jext::java_awt_Frame> frame;
    static std::atomic<bool> focusIn;
    static std::atomic<bool> fullRedraw;
    static jvm::Ref<jext::java_awt_Canvas> canvas;
    static jvm::Ref<jext::java_awt_Frame> fullScreenFrame;
    static int canvasWidth;
    static int canvasHeight;
    static int leftMargin;
    static int topMargin;
    static bool focus;
    static std::atomic<bool> replaceCanvas;
    static std::atomic<int64_t> lastCanvasReplace;
    static jvm::Ref<GameShell> instance;
    static bool shutdown_;
    static int logicTimePointer;
    static int frameHeight;
    static int clientBuild;
    static int frameWidth;
    static bool isJava5OrLater;
    static int minimumDelay;
    static double VARIABLE_RENDER_RATE;
    static int64_t VARIABLE_RENDER_RATE_NS;  // initializer not ported
    static constexpr double FIXED_UPDATE_RATE = 20.0;
    static constexpr int64_t FIXED_UPDATE_RATE_NS = INT64_C(20000000);
    static jvm::Ref<jext::java_lang_Thread> thread;
    static int64_t killTime;
    static bool openWindowJavaScript;
    static int instances;
    static jvm::Ref<Timer> timer;
    static int logicCycles;
    static int redrawTimePointer;
    static int partialRedraws;
    static double framesPerSecond;
    static int maxMemory;
    static jvm::Ref<SignLink> signLink2;
    bool error_ = false;
    static double canvasScale;
    static double subpixelX;
    static double subpixelY;
    // Not in Java: HD's canvas made smaller than the window by the HUD's scale, and drawn over all of it.
    // The 3D scene still has every pixel of the window. mode is DisplayMode's.
    static void fitCanvas(int mode);
    // How large a scale the window has room for: the game needs 765 x 503.
    static double hudScaleLimit(int width, int height);
    static bool hudScaled() { return canvasScaleX != 1.0 || canvasScaleY != 1.0; }
    // A length on the canvas from a place on it, and that place, in the window's pixels.
    static int windowX(int x);
    static int windowY(int y);
    static int windowWidth(int x, int width);
    static int windowHeight(int y, int height);
    static double canvasScaleX, canvasScaleY;  // canvasScale, exactly: the canvas is a whole number of pixels
    static int64_t updateDelta;
    static int64_t renderDelta;
    int64_t lastFpsUpdate = INT64_C(0);
    jvm::JArray<double> lastFps;
    int lastFpsIndex = 0;

    GameShell();
    virtual ~GameShell();

    static void providesignlink(jvm::Ref<SignLink> signLink);
    static void getMaxMemory();
    static void flush(jvm::Ref<SignLink> signLink, jvm::Ref<jvm::JObject> source);
    static void resetTimer();
    static void setFpsTarget(int fps);
    static void updateCanvasSize();
    static void paintFrameLetterbox();
    void focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event);
    virtual void mainLoop() = 0;
    void windowClosing(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    void windowIconified(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    void windowDeactivated(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    jvm::Ref<jext::java_applet_AppletContext> getAppletContext();
    void focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event);
    void windowClosed(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    bool isHostnameValid();
    void addCanvas();  // synchronized
    void destroy();
    void update(jvm::Ref<jext::java_awt_Graphics> graphics);
    void error(jvm::String error);
    virtual void mainQuit() = 0;
    virtual void reset() = 0;
    jvm::Ref<jext::java_net_URL> getDocumentBase();
    void paint(jvm::Ref<jext::java_awt_Graphics> graphics);  // synchronized
    void windowDeiconified(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    void shutdown(bool clean);
    void windowActivated(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    void mainLoopWrapper();
    static jvm::Ref<jext::java_awt_GraphicsDevice> getCurrentDevice();
    void mainRedrawWrapper();
    virtual void mainRedraw() = 0;
    jvm::Ref<jext::java_net_URL> getCodeBase();
    virtual double calcUpdateDelta(double value);
    virtual double calcRenderDelta(double value);
    virtual void mainInputLoop();
    void run();
    jvm::String getParameter(jvm::String name);
    virtual void mainInit() = 0;
    void stop();
    virtual void init() = 0;
    void startApplication(int cacheId, jvm::String cacheSubDir);
    void setWindowTitle();
    void configureTargetFPS();
    static int displayFps();  // not in Java: the display's refresh rate
    void windowOpened(jvm::Ref<jext::java_awt_event_WindowEvent> event);
    void start();
    void startApplet(int cacheId);

    static void clinit();
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
