#ifndef RT4_CURSORMANAGER_H
#define RT4_CURSORMANAGER_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class CursorManager : public Object {
public:
    Ref<jext::java_awt_Component> component;
    Ref<jext::java_awt_Robot> robot;  // (the pointer moves through the platform layer)

    CursorManager();
    virtual ~CursorManager();

    void setCursor(Ref<jext::java_awt_Point> hotSpot, int width, Ref<jext::java_awt_Component> component, int height, Array<int> pixels);
    void setPosition(int x, int y);
    void setComponent(Ref<jext::java_awt_Component> component, bool reset);
};

} // namespace rt4

#endif
