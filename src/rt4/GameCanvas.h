#ifndef RT4_GAMECANVAS_H
#define RT4_GAMECANVAS_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GameCanvas : public jext::java_awt_Canvas {
public:
    jvm::Ref<jext::java_awt_Component> component;

    explicit GameCanvas(jvm::Ref<jext::java_awt_Component> component);
    virtual ~GameCanvas();

    void update(jvm::Ref<jext::java_awt_Graphics> graphics);
    void paint(jvm::Ref<jext::java_awt_Graphics> graphics);
};

} // namespace rt4

#endif
