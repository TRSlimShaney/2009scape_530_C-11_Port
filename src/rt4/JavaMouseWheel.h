#ifndef RT4_JAVAMOUSEWHEEL_H
#define RT4_JAVAMOUSEWHEEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/MouseWheel.h"

namespace rt4 {

class JavaMouseWheel : public MouseWheel, public jext::java_awt_event_MouseWheelListener {
public:
    int currentRotation = 0;
    int previousRotation = 0;

    JavaMouseWheel();
    virtual ~JavaMouseWheel();

    virtual void stop(jvm::Ref<jext::java_awt_Component> component) override;
    virtual int getRotation() override;  // synchronized
    void mouseWheelMoved(jvm::Ref<jext::java_awt_event_MouseWheelEvent> event);  // synchronized
    virtual void start(jvm::Ref<jext::java_awt_Component> component) override;
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
