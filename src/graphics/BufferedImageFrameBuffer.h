#ifndef RT4_BUFFEREDIMAGEFRAMEBUFFER_H
#define RT4_BUFFEREDIMAGEFRAMEBUFFER_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "graphics/FrameBuffer.h"

namespace rt4 {

class BufferedImageFrameBuffer : public FrameBuffer {
public:
    Ref<jext::java_awt_Component> component;

    BufferedImageFrameBuffer();
    virtual ~BufferedImageFrameBuffer();

    virtual void draw(Ref<jext::java_awt_Graphics> graphics) override;
    virtual void init(int height, int width, Ref<jext::java_awt_Component> component) override;
    virtual void drawAt(int width, int x, int height, Ref<jext::java_awt_Graphics> graphics, int y) override;
};

} // namespace rt4

#endif
