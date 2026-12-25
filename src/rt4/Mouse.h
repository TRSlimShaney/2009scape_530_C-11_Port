#ifndef RT4_MOUSE_H
#define RT4_MOUSE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class Mouse : public jext::java_awt_event_MouseListener, public jext::java_awt_event_MouseMotionListener, public jext::java_awt_event_FocusListener {
public:
    static int clickX;
    static int clickY;
    static int lastMouseY;
    static int lastMouseX;
    static jvm::Ref<Mouse> instance;
    static std::atomic<int> idleLoops;
    static int clickButton;
    static int pressedButton;
    static std::atomic<int64_t> pendingClickTime;
    static std::atomic<int> pendingClickX;
    static std::atomic<int> pendingPressedButton;
    static int64_t clickTime;
    static std::atomic<int> pendingClickButton;
    static std::atomic<int> currentMouseY;
    static std::atomic<int> currentMouseX;
    static std::atomic<int> pendingClickY;
    static int lastHandledClickX;
    static int64_t prevClickTime;
    static int lastHandledClickY;

    Mouse();
    virtual ~Mouse();

    static void stop(jvm::Ref<jext::java_awt_Component> component);
    static void quit();
    static void loop();
    static void start(jvm::Ref<jext::java_awt_Component> component);
    static int getIdleLoops();
    static void setIdleLoops(int value);
    void mouseMoved(jvm::Ref<jext::java_awt_event_MouseEvent> event);  // synchronized
    void focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event);  // synchronized
    void mouseDragged(jvm::Ref<jext::java_awt_event_MouseEvent> event);  // synchronized
    void mouseReleased(jvm::Ref<jext::java_awt_event_MouseEvent> event);  // synchronized
    void mouseClicked(jvm::Ref<jext::java_awt_event_MouseEvent> event);
    void focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event);
    void mousePressed(jvm::Ref<jext::java_awt_event_MouseEvent> event);  // synchronized
    void mouseExited(jvm::Ref<jext::java_awt_event_MouseEvent> event);  // synchronized
    void mouseEntered(jvm::Ref<jext::java_awt_event_MouseEvent> event);  // synchronized

    static void clinit();
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
