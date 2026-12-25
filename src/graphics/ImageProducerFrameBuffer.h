#ifndef RT4_IMAGEPRODUCERFRAMEBUFFER_H
#define RT4_IMAGEPRODUCERFRAMEBUFFER_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "graphics/FrameBuffer.h"

namespace rt4 {

class ImageProducerFrameBuffer : public FrameBuffer, public jext::java_awt_image_ImageProducer, public jext::java_awt_image_ImageObserver {
public:
    Ref<jext::java_awt_image_ImageConsumer> imageConsumer;
    Ref<jext::java_awt_image_ColorModel> colorModel;

    ImageProducerFrameBuffer();
    virtual ~ImageProducerFrameBuffer();

    void addConsumer(Ref<jext::java_awt_image_ImageConsumer> consumer);  // synchronized
    void flushPixels(int width, int height, int x, int y);  // (IIIBI)V; synchronized
    void removeConsumer(Ref<jext::java_awt_image_ImageConsumer> consumer);  // synchronized
    virtual void drawAt(int width, int x, int height, Ref<jext::java_awt_Graphics> graphics, int y) override;
    void startProduction(Ref<jext::java_awt_image_ImageConsumer> consumer);
    void setPixels();  // synchronized
    bool isConsumer(Ref<jext::java_awt_image_ImageConsumer> consumer);  // synchronized
    virtual void draw(Ref<jext::java_awt_Graphics> graphics) override;
    virtual void init(int height, int width, Ref<jext::java_awt_Component> component) override;
    bool imageUpdate(Ref<jext::java_awt_Image> image, int flags, int x, int y, int width, int height);
    void requestTopDownLeftRightResend(Ref<jext::java_awt_image_ImageConsumer> consumer);
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
