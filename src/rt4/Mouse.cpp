#include "rt4/Mouse.h"

#include "rt4/MonotonicClock.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

int Mouse::clickX = 0;
int Mouse::clickY = 0;
int Mouse::lastMouseY = 0;
int Mouse::lastMouseX = 0;
Ref<Mouse> Mouse::instance;
std::atomic<int> Mouse::idleLoops(0);
int Mouse::clickButton = 0;
int Mouse::pressedButton = 0;
std::atomic<int64_t> Mouse::pendingClickTime(INT64_C(0));
std::atomic<int> Mouse::pendingClickX(0);
std::atomic<int> Mouse::pendingPressedButton(0);
int64_t Mouse::clickTime = INT64_C(0);
std::atomic<int> Mouse::pendingClickButton(0);
std::atomic<int> Mouse::currentMouseY(-1);
std::atomic<int> Mouse::currentMouseX(-1);
std::atomic<int> Mouse::pendingClickY(0);
int Mouse::lastHandledClickX = 0;
int64_t Mouse::prevClickTime = INT64_C(0);
int Mouse::lastHandledClickY = 0;

Mouse::Mouse() {
}

Mouse::~Mouse() {
}

void Mouse::stop(Ref<jext::java_awt_Component> component) {
    component->removeMouseListener(Ref<jext::java_awt_event_MouseListener>(instance));
    component->removeMouseMotionListener(Ref<jext::java_awt_event_MouseMotionListener>(instance));
    component->removeFocusListener(Ref<jext::java_awt_event_FocusListener>(instance));
    pendingPressedButton = 0;
}

void Mouse::quit() {
    if (instance != nullptr) {
        Ref<Mouse> mutex = instance;
        {
            JSYNCHRONIZED(instance->monitor);
            instance = nullptr;
        }
    }
}

void Mouse::loop() {
    Ref<Mouse> mutex = instance;
    {
        JSYNCHRONIZED(instance->monitor);
        pressedButton = pendingPressedButton;
        lastMouseX = currentMouseX;
        lastMouseY = currentMouseY;
        clickButton = pendingClickButton;
        clickX = pendingClickX;
        idleLoops++;
        clickY = pendingClickY;
        clickTime = pendingClickTime;
        pendingClickButton = 0;
    }
}

void Mouse::start(Ref<jext::java_awt_Component> component) {
    component->addMouseListener(Ref<jext::java_awt_event_MouseListener>(instance));
    component->addMouseMotionListener(Ref<jext::java_awt_event_MouseMotionListener>(instance));
    component->addFocusListener(Ref<jext::java_awt_event_FocusListener>(instance));
}

int Mouse::getIdleLoops() {
    return idleLoops;
}

void Mouse::setIdleLoops(int value) {
    Ref<Mouse> mutex = instance;
    {
        JSYNCHRONIZED(instance->monitor);
        idleLoops = value;
    }
}

void Mouse::mouseMoved(Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        idleLoops = 0;
        currentMouseX = event->getX();
        currentMouseY = event->getY();
    }
}

void Mouse::focusLost(Ref<jext::java_awt_event_FocusEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        pendingPressedButton = 0;
    }
}

void Mouse::mouseDragged(Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    int x = event->getX();
    int y = event->getY();
    if (jext::isMiddleMouseButton(event)) {
        return;
    }
    if (instance != nullptr) {
        idleLoops = 0;
        currentMouseX = x;
        currentMouseY = y;
    }
}

void Mouse::mouseReleased(Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        idleLoops = 0;
        pendingPressedButton = 0;
        int modifiers = event->getModifiers();
        if ((modifiers & 0x10) == 0) {
        }
        if ((modifiers & 0x4) == 0) {
        }
        if ((modifiers & 0x8) == 0) {
        }
    }
    if (event->isPopupTrigger()) {
        event->consume();
    }
}

void Mouse::mouseClicked(Ref<jext::java_awt_event_MouseEvent> event) {
    if (event->isPopupTrigger()) {
        event->consume();
    }
}

void Mouse::focusGained(Ref<jext::java_awt_event_FocusEvent> event) {
}

void Mouse::mousePressed(Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    if (jext::isMiddleMouseButton(event)) {
        return;
    }
    if (instance != nullptr) {
        idleLoops = 0;
        pendingClickX = event->getX();
        pendingClickY = event->getY();
        pendingClickTime = MonotonicClock::currentTimeMillis();
        if ((event->getModifiersEx() & jext::java_awt_event_InputEvent::BUTTON3_DOWN_MASK) == 0) {
            pendingClickButton = 1;
            pendingPressedButton = 1;
        } else {
            pendingClickButton = 2;
            pendingPressedButton = 2;
        }
        int modifiers = event->getModifiers();
        if ((modifiers & 0x10) == 0) {
        }
        if ((modifiers & 0x4) != 0) {
        }
        if ((modifiers & 0x8) != 0) {
        }
    }
    if (event->isPopupTrigger()) {
        event->consume();
    }
}

void Mouse::mouseExited(Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        idleLoops = 0;
        currentMouseX = -1;
        currentMouseY = -1;
    }
}

void Mouse::mouseEntered(Ref<jext::java_awt_event_MouseEvent> event) {
    JSYNCHRONIZED(monitor);
    if (instance != nullptr) {
        idleLoops = 0;
        currentMouseX = event->getX();
        currentMouseY = event->getY();
    }
}

// static initializers, in Java's textual order
void Mouse::clinit() {
    instance = jnew<Mouse>();
}

} // namespace rt4
