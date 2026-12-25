#include "rt4/JavaMouseWheel.h"

#include "rt4/MouseWheel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JavaMouseWheel::JavaMouseWheel() {
}

JavaMouseWheel::~JavaMouseWheel() {
}

void JavaMouseWheel::stop(Ref<jext::java_awt_Component> component) {
    component->removeMouseWheelListener(Ref<jext::java_awt_event_MouseWheelListener>(this));
}

int JavaMouseWheel::getRotation() {
    JSYNCHRONIZED(monitor);
    int rotation = currentRotation;
    currentRotation = 0;
    return rotation;
}

void JavaMouseWheel::mouseWheelMoved(Ref<jext::java_awt_event_MouseWheelEvent> event) {
    JSYNCHRONIZED(monitor);
    previousRotation = currentRotation;
    currentRotation += event->getWheelRotation();
}

void JavaMouseWheel::start(Ref<jext::java_awt_Component> component) {
    component->addMouseWheelListener(Ref<jext::java_awt_event_MouseWheelListener>(this));
}

} // namespace rt4
