#ifndef RT4_FRAMEBUFFER_H
#define RT4_FRAMEBUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FrameBuffer : public virtual jvm::JObject {  // Java abstract class
public:
    jvm::JArray<int> pixels;
    jvm::Ref<jext::java_awt_Image> image;
    int height{};
    int width{};

    FrameBuffer();
    virtual ~FrameBuffer();

    static jvm::Ref<FrameBuffer> create(int width, int height, jvm::Ref<jext::java_awt_Component> component);
    virtual void draw(jvm::Ref<jext::java_awt_Graphics> graphics) = 0;
    void makeTarget();
    virtual void drawAt(int x, int y, int width, jvm::Ref<jext::java_awt_Graphics> graphics, int height) = 0;
    virtual void init(int width, int height, jvm::Ref<jext::java_awt_Component> component) = 0;
};

} // namespace rt4

#endif
