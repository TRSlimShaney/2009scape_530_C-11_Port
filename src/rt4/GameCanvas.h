#ifndef RT4_GAMECANVAS_H
#define RT4_GAMECANVAS_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GameCanvas : public jext::java_awt_Canvas {
public:
    Ref<jext::java_awt_Component> component;

    explicit GameCanvas(Ref<jext::java_awt_Component> component);
    virtual ~GameCanvas();

    void update(Ref<jext::java_awt_Graphics> graphics);
    void paint(Ref<jext::java_awt_Graphics> graphics);
};

} // namespace rt4

#endif
