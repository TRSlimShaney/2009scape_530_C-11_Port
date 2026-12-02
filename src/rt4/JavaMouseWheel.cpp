// rt4/JavaMouseWheel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/JavaMouseWheel.h"

#include "rt4/MouseWheel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- JavaMouseWheel --------------------------------------------------------

JavaMouseWheel::JavaMouseWheel() {
}

JavaMouseWheel::~JavaMouseWheel() {
}

// client!o.a (ZLjava/awt/Component;)V
void JavaMouseWheel::stop(jvm::Ref<jext::java_awt_Component> component) {
    RT4_NOT_PORTED("JavaMouseWheel.stop(Component)");
    /* Java:
    {
        component.removeMouseWheelListener(this);
    }
    */
}

// client!o.a (I)I
jint JavaMouseWheel::getRotation() {
    JSYNCHRONIZED(monitor);
    jint rotation = this->currentRotation;
    this->currentRotation = 0;
    return rotation;
}

// client!o.mouseWheelMoved (Ljava/awt/event/MouseWheelEvent;)V
void JavaMouseWheel::mouseWheelMoved(jvm::Ref<jext::java_awt_event_MouseWheelEvent> event) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("JavaMouseWheel.mouseWheelMoved(MouseWheelEvent)");
    /* Java:
    {
        this.previousRotation = this.currentRotation;
        this.currentRotation += event.getWheelRotation();
    }
    */
}

// client!o.a (Ljava/awt/Component;I)V
void JavaMouseWheel::start(jvm::Ref<jext::java_awt_Component> component) {
    RT4_NOT_PORTED("JavaMouseWheel.start(Component)");
    /* Java:
    {
        component.addMouseWheelListener(this);
    }
    */
}


} // namespace rt4
