// rt4/GameShell.java -> C++11. Hand-ported.
#ifndef RT4_GAMESHELL_H
#define RT4_GAMESHELL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class SignLink;
class Timer;

// client!rc
class GameShell : public jext::java_applet_Applet, public jext::java_lang_Runnable, public jext::java_awt_event_FocusListener, public jext::java_awt_event_WindowListener {  // Java abstract class
public:
    static jvm::JArray<jlong> logicTimes;  // client!sh.l [J
    static jvm::JArray<jlong> redrawTimes;  // client!ah.k [J
    static jvm::Ref<SignLink> signLink;  // client!fk.l Lsignlink!ll;
    static jvm::Ref<jext::java_awt_Frame> frame;  // client!d.Y Ljava/awt/Frame;
    static std::atomic<jboolean> focusIn;  // client!t.m Z
    static std::atomic<jboolean> fullRedraw;  // client!fh.P Z
    static jvm::Ref<jext::java_awt_Canvas> canvas;  // client!md.L Ljava/awt/Canvas;
    static jvm::Ref<jext::java_awt_Frame> fullScreenFrame;  // client!fh.Y Ljava/awt/Frame;
    static jint canvasWidth;  // client!dl.d I
    static jint canvasHeight;  // client!uj.B I
    static jint leftMargin;  // client!lf.f I
    static jint topMargin;  // client!od.e I
    static jboolean focus;  // client!ca.ab Z
    static std::atomic<jboolean> replaceCanvas;  // client!cl.bb Z
    static std::atomic<jlong> lastCanvasReplace;  // client!tk.c J
    static jvm::Ref<GameShell> instance;  // client!sj.F Lclient!rc;
    static jboolean shutdown_;  // client!eh.a Z
    static jint logicTimePointer;  // client!ve.F I
    static jint frameHeight;  // client!jh.c I
    static jint clientBuild;  // client!kd.pb I
    static jint frameWidth;  // client!fl.U I
    static jboolean isJava5OrLater;  // client!tc.f Z
    static jint minimumDelay;  // client!sf.d I
    static jdouble VARIABLE_RENDER_RATE;  // client!ba.B I
    static jlong VARIABLE_RENDER_RATE_NS;  // initializer not ported
    static constexpr jdouble FIXED_UPDATE_RATE = 20.0;
    static constexpr jlong FIXED_UPDATE_RATE_NS = INT64_C(20000000);
    static jvm::Ref<jext::java_lang_Thread> thread;  // client!cm.b Ljava/lang/Thread;
    static jlong killTime;  // client!fl.w J
    static jboolean openWindowJavaScript;  // client!da.M Z
    static jint instances;  // client!fi.l I
    static jvm::Ref<Timer> timer;  // client!qe.v Lclient!s;
    static jint logicCycles;  // client!sg.p I
    static jint redrawTimePointer;  // client!ii.i I
    static jint partialRedraws;  // client!ol.fb I
    static jdouble framesPerSecond;  // client!tk.v I
    static jint maxMemory;  // client!te.C I
    static jvm::Ref<SignLink> signLink2;  // client!fh.cb Lsignlink!ll;
    jboolean error_ = false;  // client!rc.b Z
    static jdouble canvasScale;
    static jdouble subpixelX;
    static jdouble subpixelY;
    // Not in Java: HD's canvas made smaller than the window by the HUD's scale, and drawn over all of it.
    // The 3D scene still has every pixel of the window. mode is DisplayMode's.
    static void fitCanvas(jint mode);
    // How large a scale the window has room for: the game needs 765 x 503.
    static jdouble hudScaleLimit(jint width, jint height);
    static jboolean hudScaled() { return canvasScaleX != 1.0 || canvasScaleY != 1.0; }
    // A length on the canvas from a place on it, and that place, in the window's pixels.
    static jint windowX(jint x);
    static jint windowY(jint y);
    static jint windowWidth(jint x, jint width);
    static jint windowHeight(jint y, jint height);
    static jdouble canvasScaleX, canvasScaleY;  // canvasScale, exactly: the canvas is a whole number of pixels
    static jlong updateDelta;
    static jlong renderDelta;
    jlong lastFpsUpdate = INT64_C(0);
    jvm::JArray<jdouble> lastFps;
    jint lastFpsIndex = 0;

    GameShell();
    virtual ~GameShell();

    static void providesignlink(jvm::Ref<SignLink> signLink);  // client!rc.providesignlink (Lsignlink!ll;)V
    static void getMaxMemory();  // client!sd.e (I)V
    static void flush(jvm::Ref<SignLink> signLink, jvm::Ref<jvm::JObject> source);  // client!la.a (Lsignlink!ll;Ljava/lang/Object;I)V
    static void resetTimer();  // client!ta.a (Z)V
    static void setFpsTarget(jint fps);  // client!ja.a (II)V
    static void updateCanvasSize();  // client!qh.a (Z)V
    static void paintFrameLetterbox();  // client!l.b (I)V
    void focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event);  // client!rc.focusLost (Ljava/awt/event/FocusEvent;)V
    virtual void mainLoop() = 0;  // client!rc.a (B)V
    void windowClosing(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowClosing (Ljava/awt/event/WindowEvent;)V
    void windowIconified(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowIconified (Ljava/awt/event/WindowEvent;)V
    void windowDeactivated(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowDeactivated (Ljava/awt/event/WindowEvent;)V
    jvm::Ref<jext::java_applet_AppletContext> getAppletContext();  // client!rc.getAppletContext ()Ljava/applet/AppletContext;
    void focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event);  // client!rc.focusGained (Ljava/awt/event/FocusEvent;)V
    void windowClosed(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowClosed (Ljava/awt/event/WindowEvent;)V
    jboolean isHostnameValid();  // client!rc.b (I)Z
    void addCanvas();  // client!rc.b (B)V; synchronized
    void destroy();  // client!rc.destroy ()V
    void update(jvm::Ref<jext::java_awt_Graphics> graphics);  // client!rc.update (Ljava/awt/Graphics;)V
    void error(jvm::String error);  // client!rc.a (Ljava/lang/String;I)V
    virtual void mainQuit() = 0;  // client!rc.c (B)V
    virtual void reset() = 0;  // client!rc.c (I)V
    jvm::Ref<jext::java_net_URL> getDocumentBase();  // client!rc.getDocumentBase ()Ljava/net/URL;
    void paint(jvm::Ref<jext::java_awt_Graphics> graphics);  // client!rc.paint (Ljava/awt/Graphics;)V; synchronized
    void windowDeiconified(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowDeiconified (Ljava/awt/event/WindowEvent;)V
    void shutdown(jboolean clean);  // client!rc.a (IZ)V
    void windowActivated(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowActivated (Ljava/awt/event/WindowEvent;)V
    void mainLoopWrapper();  // client!rc.b (Z)V
    static jvm::Ref<jext::java_awt_GraphicsDevice> getCurrentDevice();
    void mainRedrawWrapper();  // client!rc.e (I)V
    virtual void mainRedraw() = 0;  // client!rc.f (I)V
    jvm::Ref<jext::java_net_URL> getCodeBase();  // client!rc.getCodeBase ()Ljava/net/URL;
    virtual jdouble calcUpdateDelta(jdouble value);
    virtual jdouble calcRenderDelta(jdouble value);
    virtual void mainInputLoop();
    void run();  // client!rc.run ()V
    jvm::String getParameter(jvm::String name);  // client!rc.getParameter (Ljava/lang/String;)Ljava/lang/String;
    virtual void mainInit() = 0;  // client!rc.g (I)V
    void stop();  // client!rc.stop ()V
    virtual void init() = 0;  // client!rc.init ()V
    void startApplication(jint cacheId, jvm::String cacheSubDir);  // client!rc.a (IIZILjava/lang/String;III)V
    void setWindowTitle();
    void configureTargetFPS();
    static jint displayFps();  // not in Java: the display's refresh rate
    void windowOpened(jvm::Ref<jext::java_awt_event_WindowEvent> event);  // client!rc.windowOpened (Ljava/awt/event/WindowEvent;)V
    void start();  // client!rc.start ()V
    void startApplet(jint cacheId);  // client!rc.a (BIIII)V

    static void clinit();
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
