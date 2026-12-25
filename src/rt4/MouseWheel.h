#ifndef RT4_MOUSEWHEEL_H
#define RT4_MOUSEWHEEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class MouseWheel : public virtual jvm::JObject {  // Java abstract class
public:
    static int wheelRotation;

    MouseWheel();
    virtual ~MouseWheel();

    static Ref<MouseWheel> create();
    virtual int getRotation() = 0;
    virtual void stop(Ref<jext::java_awt_Component> component) = 0;
    virtual void start(Ref<jext::java_awt_Component> component) = 0;
};

} // namespace rt4

#endif
