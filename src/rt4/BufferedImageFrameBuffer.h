// rt4/BufferedImageFrameBuffer.java -> C++11. Hand-ported.
#ifndef RT4_BUFFEREDIMAGEFRAMEBUFFER_H
#define RT4_BUFFEREDIMAGEFRAMEBUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/FrameBuffer.h"

namespace rt4 {

// client!ti
class BufferedImageFrameBuffer : public FrameBuffer {  // Java class
public:
    jvm::Ref<jext::java_awt_Component> component;  // client!ti.p Ljava/awt/Component;

    BufferedImageFrameBuffer();
    virtual ~BufferedImageFrameBuffer();

    virtual void draw(jvm::Ref<jext::java_awt_Graphics> graphics) override;  // client!ti.a (IILjava/awt/Graphics;I)V
    virtual void init(jint height, jint width, jvm::Ref<jext::java_awt_Component> component) override;  // client!ti.a (IZILjava/awt/Component;)V
    virtual void drawAt(jint width, jint x, jint height, jvm::Ref<jext::java_awt_Graphics> graphics, jint y) override;  // client!ti.a (IIIILjava/awt/Graphics;I)V
};

} // namespace rt4

#endif
