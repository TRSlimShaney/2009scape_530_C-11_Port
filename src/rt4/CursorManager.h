#ifndef RT4_CURSORMANAGER_H
#define RT4_CURSORMANAGER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class CursorManager : public jvm::JObject {
public:
    jvm::Ref<jext::java_awt_Component> component;
    jvm::Ref<jext::java_awt_Robot> robot;  // (the pointer moves through the platform layer)

    CursorManager();
    virtual ~CursorManager();

    void setCursor(jvm::Ref<jext::java_awt_Point> hotSpot, int width, jvm::Ref<jext::java_awt_Component> component, int height, jvm::JArray<int> pixels);
    void setPosition(int x, int y);
    void setComponent(jvm::Ref<jext::java_awt_Component> component, bool reset);
};

} // namespace rt4

#endif
