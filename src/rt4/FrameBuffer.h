#ifndef RT4_FRAMEBUFFER_H
#define RT4_FRAMEBUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FrameBuffer : public virtual jvm::JObject {  // Java abstract class
public:
    JArray<int> pixels;
    Ref<jext::java_awt_Image> image;
    int height{};
    int width{};

    FrameBuffer();
    virtual ~FrameBuffer();

    static Ref<FrameBuffer> create(int width, int height, Ref<jext::java_awt_Component> component);
    virtual void draw(Ref<jext::java_awt_Graphics> graphics) = 0;
    void makeTarget();
    virtual void drawAt(int x, int y, int width, Ref<jext::java_awt_Graphics> graphics, int height) = 0;
    virtual void init(int width, int height, Ref<jext::java_awt_Component> component) = 0;
};

} // namespace rt4

#endif
