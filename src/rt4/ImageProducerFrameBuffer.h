#ifndef RT4_IMAGEPRODUCERFRAMEBUFFER_H
#define RT4_IMAGEPRODUCERFRAMEBUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/FrameBuffer.h"

namespace rt4 {

class ImageProducerFrameBuffer : public FrameBuffer, public jext::java_awt_image_ImageProducer, public jext::java_awt_image_ImageObserver {
public:
    jvm::Ref<jext::java_awt_image_ImageConsumer> imageConsumer;
    jvm::Ref<jext::java_awt_image_ColorModel> colorModel;

    ImageProducerFrameBuffer();
    virtual ~ImageProducerFrameBuffer();

    void addConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer);  // synchronized
    void flushPixels(int width, int height, int x, int y);  // (IIIBI)V; synchronized
    void removeConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer);  // synchronized
    virtual void drawAt(int width, int x, int height, jvm::Ref<jext::java_awt_Graphics> graphics, int y) override;
    void startProduction(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer);
    void setPixels();  // synchronized
    bool isConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer);  // synchronized
    virtual void draw(jvm::Ref<jext::java_awt_Graphics> graphics) override;
    virtual void init(int height, int width, jvm::Ref<jext::java_awt_Component> component) override;
    bool imageUpdate(jvm::Ref<jext::java_awt_Image> image, int flags, int x, int y, int width, int height);
    void requestTopDownLeftRightResend(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer);
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
