// rt4/Mouse.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Mouse.h"

#include "rt4/MonotonicClock.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Mouse -----------------------------------------------------------------

jint Mouse::clickX = 0;
jint Mouse::clickY = 0;
jint Mouse::lastMouseY = 0;
jint Mouse::lastMouseX = 0;
jvm::Ref<Mouse> Mouse::instance;
std::atomic<jint> Mouse::idleLoops(0);
jint Mouse::clickButton = 0;
jint Mouse::pressedButton = 0;
std::atomic<jlong> Mouse::pendingClickTime(INT64_C(0));
std::atomic<jint> Mouse::pendingClickX(0);
std::atomic<jint> Mouse::pendingPressedButton(0);
jlong Mouse::clickTime = INT64_C(0);
std::atomic<jint> Mouse::pendingClickButton(0);
std::atomic<jint> Mouse::currentMouseY(-1);
std::atomic<jint> Mouse::currentMouseX(-1);
std::atomic<jint> Mouse::pendingClickY(0);
jint Mouse::lastHandledClickX = 0;
jlong Mouse::prevClickTime = INT64_C(0);
jint Mouse::lastHandledClickY = 0;

Mouse::Mouse() {
}

Mouse::~Mouse() {
}

// client!sc.a (ILjava/awt/Component;)V
void Mouse::stop(jvm::Ref<jext::java_awt_Component> component) {
    RT4_NOT_PORTED("Mouse.stop(Component)");
    /* Java:
    {
        component.removeMouseListener(instance);
        component.removeMouseMotionListener(instance);
        component.removeFocusListener(instance);
        pendingPressedButton = 0;
    }
    */
}

// client!ug.a (I)V
void Mouse::quit() {
    if (Mouse::instance != nullptr) {
        jvm::Ref<Mouse> mutex = Mouse::instance;
        {
            JSYNCHRONIZED(Mouse::instance->monitor);
            Mouse::instance = nullptr;
        }
    }
}

// client!ii.b (I)V
void Mouse::loop() {
    jvm::Ref<Mouse> mutex = Mouse::instance;
    {
        JSYNCHRONIZED(Mouse::instance->monitor);
        Mouse::pressedButton = Mouse::pendingPressedButton;
        Mouse::lastMouseX = Mouse::currentMouseX;
        Mouse::lastMouseY = Mouse::currentMouseY;
        Mouse::clickButton = Mouse::pendingClickButton;
        Mouse::clickX = Mouse::pendingClickX;
        Mouse::idleLoops++;
        Mouse::clickY = Mouse::pendingClickY;
        Mouse::clickTime = Mouse::pendingClickTime;
        Mouse::pendingClickButton = 0;
    }
}

// client!h.a (Ljava/awt/Component;Z)V
void Mouse::start(jvm::Ref<jext::java_awt_Component> component) {
    RT4_NOT_PORTED("Mouse.start(Component)");
    /* Java:
    {
        component.addMouseListener(instance);
        component.addMouseMotionListener(instance);
        component.addFocusListener(instance);
    }
    */
}

// client!lc.a (B)I
jint Mouse::getIdleLoops() {
    return Mouse::idleLoops;
}

// client!dl.a (II)V
void Mouse::setIdleLoops(jint value) {
    jvm::Ref<Mouse> mutex = Mouse::instance;
    {
        JSYNCHRONIZED(Mouse::instance->monitor);
        Mouse::idleLoops = value;
    }
}

// client!ug.mouseMoved (Ljava/awt/event/MouseEvent;)V
void Mouse::mouseMoved(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("Mouse.mouseMoved(MouseEvent)");
    /* Java:
    {
        if (instance != null) {
            idleLoops = 0;
            currentMouseX = event.getX();
            currentMouseY = event.getY();
        }
    }
    */
}

// client!ug.focusLost (Ljava/awt/event/FocusEvent;)V
void Mouse::focusLost(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
    JSYNCHRONIZED(monitor);
    if (Mouse::instance != nullptr) {
        Mouse::pendingPressedButton = 0;
    }
}

// client!ug.mouseDragged (Ljava/awt/event/MouseEvent;)V
void Mouse::mouseDragged(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("Mouse.mouseDragged(MouseEvent)");
    /* Java:
    {
        int x = event.getX();
        int y = event.getY();

        if (SwingUtilities.isMiddleMouseButton(event)) return;

        if (instance != null) {
            idleLoops = 0;
            currentMouseX = x;
            currentMouseY = y;
        }
    }
    */
}

// client!ug.mouseReleased (Ljava/awt/event/MouseEvent;)V
void Mouse::mouseReleased(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("Mouse.mouseReleased(MouseEvent)");
    /* Java:
    {
        if (instance != null) {
            idleLoops = 0;
            pendingPressedButton = 0;
            int modifiers = event.getModifiers();
            if ((modifiers & 0x10) == 0) {
            }
            if ((modifiers & 0x4) == 0) {
            }
            if ((modifiers & 0x8) == 0) {
            }
        }
        if (event.isPopupTrigger()) {
            event.consume();
        }
    }
    */
}

// client!ug.mouseClicked (Ljava/awt/event/MouseEvent;)V
void Mouse::mouseClicked(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    RT4_NOT_PORTED("Mouse.mouseClicked(MouseEvent)");
    /* Java:
    {
        if (event.isPopupTrigger()) {
            event.consume();
        }
    }
    */
}

// client!ug.focusGained (Ljava/awt/event/FocusEvent;)V
void Mouse::focusGained(jvm::Ref<jext::java_awt_event_FocusEvent> event) {
}

// client!ug.mousePressed (Ljava/awt/event/MouseEvent;)V
void Mouse::mousePressed(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("Mouse.mousePressed(MouseEvent)");
    /* Java:
    {
        if (SwingUtilities.isMiddleMouseButton(event)) {
            return;
        }

        if (instance != null) {
            idleLoops = 0;
            pendingClickX = event.getX();
            pendingClickY = event.getY();
            pendingClickTime = MonotonicClock.currentTimeMillis();
            if ((event.getModifiersEx() & MouseEvent.BUTTON3_DOWN_MASK) == 0) {
                pendingClickButton = 1;
                pendingPressedButton = 1;
            } else {
                pendingClickButton = 2;
                pendingPressedButton = 2;
            }
            int modifiers = event.getModifiers();
            if ((modifiers & 0x10) == 0) {
            }
            if ((modifiers & 0x4) != 0) {
            }
            if ((modifiers & 0x8) != 0) {
            }
        }
        if (event.isPopupTrigger()) {
            event.consume();
        }
    }
    */
}

// client!ug.mouseExited (Ljava/awt/event/MouseEvent;)V
void Mouse::mouseExited(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    if (Mouse::instance != nullptr) {
        Mouse::idleLoops = 0;
        Mouse::currentMouseX = -1;
        Mouse::currentMouseY = -1;
    }
}

// client!ug.mouseEntered (Ljava/awt/event/MouseEvent;)V
void Mouse::mouseEntered(jvm::Ref<jext::java_awt_event_MouseEvent> event) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("Mouse.mouseEntered(MouseEvent)");
    /* Java:
    {
        if (instance != null) {
            idleLoops = 0;
            currentMouseX = event.getX();
            currentMouseY = event.getY();
        }
    }
    */
}

// static initializers, in Java's textual order
void Mouse::clinit() {
    instance = jvm::jnew<Mouse>();
}


} // namespace rt4
