// rt4/ImageProducerFrameBuffer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ImageProducerFrameBuffer.h"

#include "rt4/FrameBuffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ImageProducerFrameBuffer ----------------------------------------------

ImageProducerFrameBuffer::ImageProducerFrameBuffer() {
}

ImageProducerFrameBuffer::~ImageProducerFrameBuffer() {
}

// client!di.addConsumer (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::addConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("ImageProducerFrameBuffer.addConsumer(ImageConsumer)");
    /* Java:
    {
        this.imageConsumer = consumer;
        consumer.setDimensions(this.width, this.height);
        consumer.setProperties(null);
        consumer.setColorModel(this.colorModel);
        consumer.setHints(14);
    }
    */
}

// client!di.a (IIIBI)V
void ImageProducerFrameBuffer::flushPixels(jint width, jint height, jint x, jint y) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("ImageProducerFrameBuffer.flushPixels(int, int, int, int)");
    /* Java:
    {
        if (this.imageConsumer != null) {
            this.imageConsumer.setPixels(x, y, width, height, this.colorModel, this.pixels, y * this.width + x, this.width);
            this.imageConsumer.imageComplete(2);
        }
    }
    */
}

// client!di.removeConsumer (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::removeConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    if (this->imageConsumer == consumer) {
        this->imageConsumer = nullptr;
    }
}

// client!di.a (IIIILjava/awt/Graphics;I)V
void ImageProducerFrameBuffer::drawAt(jint width, jint x, jint height, jvm::Ref<jext::java_awt_Graphics> graphics, jint y) {
    RT4_NOT_PORTED("ImageProducerFrameBuffer.drawAt(int, int, int, Graphics, int)");
    /* Java:
    {
        this.flushPixels(width, height, x, y);
        Shape shape = graphics.getClip();
        graphics.clipRect(x, y, width, height);
        graphics.drawImage(this.image, 0, 0, this);
        graphics.setClip(shape);
    }
    */
}

// client!di.startProduction (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::startProduction(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    this->addConsumer(consumer);
}

// client!di.c (I)V
void ImageProducerFrameBuffer::setPixels() {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("ImageProducerFrameBuffer.setPixels()");
    /* Java:
    {
        if (this.imageConsumer != null) {
            this.imageConsumer.setPixels(0, 0, this.width, this.height, this.colorModel, this.pixels, 0, this.width);
            this.imageConsumer.imageComplete(2);
        }
    }
    */
}

// client!di.isConsumer (Ljava/awt/image/ImageConsumer;)Z
jboolean ImageProducerFrameBuffer::isConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    return this->imageConsumer == consumer;
}

// client!di.a (IILjava/awt/Graphics;I)V
void ImageProducerFrameBuffer::draw(jvm::Ref<jext::java_awt_Graphics> graphics) {
    RT4_NOT_PORTED("ImageProducerFrameBuffer.draw(Graphics)");
    /* Java:
    {
        this.setPixels();
        graphics.drawImage(this.image, 0, 0, this);
    }
    */
}

// client!di.a (IZILjava/awt/Component;)V
void ImageProducerFrameBuffer::init(jint height, jint width, jvm::Ref<jext::java_awt_Component> component) {
    RT4_NOT_PORTED("ImageProducerFrameBuffer.init(int, int, Component)");
    /* Java:
    {
        this.height = height;
        this.pixels = new int[width * height + 1];
        this.width = width;
        this.colorModel = new DirectColorModel(32, 16711680, 65280, 255);
        this.image = component.createImage(this);
        this.setPixels();
        component.prepareImage(this.image, this);
        this.setPixels();
        component.prepareImage(this.image, this);
        this.setPixels();
        component.prepareImage(this.image, this);
        this.makeTarget();
    }
    */
}

// client!di.imageUpdate (Ljava/awt/Image;IIIII)Z
jboolean ImageProducerFrameBuffer::imageUpdate(jvm::Ref<jext::java_awt_Image> image, jint flags, jint x, jint y, jint width, jint height) {
    return true;
}

// client!di.requestTopDownLeftRightResend (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::requestTopDownLeftRightResend(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
}


} // namespace rt4
