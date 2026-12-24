// rt4/ImageProducerFrameBuffer.java -> C++11. Hand-ported.
#include "rt4/ImageProducerFrameBuffer.h"

#include "rt4/FrameBuffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ImageProducerFrameBuffer ----------------------------------------------

// FrameBuffer.create's fallback when BufferedImageFrameBuffer fails. In Java this object feeds its
// pixels to an AWT image through the ImageProducer interface, pushing them again before each draw.
// The port has no AWT image: Graphics::drawPixels draws the pixel array itself, so there is
// nothing to push, and drawing gives the same picture.

ImageProducerFrameBuffer::ImageProducerFrameBuffer() {
}

ImageProducerFrameBuffer::~ImageProducerFrameBuffer() {
}

// client!di.addConsumer (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::addConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    this->imageConsumer = consumer;
    // Java then tells the consumer the image's size, colour model and hints
}

// client!di.a (IIIBI)V
void ImageProducerFrameBuffer::flushPixels(jint width, jint height, jint x, jint y) {
    JSYNCHRONIZED(monitor);
    // Java: imageConsumer.setPixels(the rectangle), imageComplete(SINGLEFRAMEDONE)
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
    this->flushPixels(width, height, x, y);
    Ref<jext::java_awt_Rectangle> clip = graphics->getClipBounds();
    graphics->clipRect(x, y, width, height);
    graphics->drawPixels(this->pixels.data(), this->width, this->height, 0, 0);
    if (clip == nullptr) {
        graphics->clearClip();
    } else {
        graphics->setClip(clip->x, clip->y, clip->width, clip->height);
    }
}

// client!di.startProduction (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::startProduction(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    this->addConsumer(consumer);
}

// client!di.c (I)V
void ImageProducerFrameBuffer::setPixels() {
    JSYNCHRONIZED(monitor);
    // Java: imageConsumer.setPixels(everything), imageComplete(SINGLEFRAMEDONE)
}

// client!di.isConsumer (Ljava/awt/image/ImageConsumer;)Z
jboolean ImageProducerFrameBuffer::isConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    return this->imageConsumer == consumer;
}

// client!di.a (IILjava/awt/Graphics;I)V
void ImageProducerFrameBuffer::draw(jvm::Ref<jext::java_awt_Graphics> graphics) {
    this->setPixels();
    graphics->drawPixels(this->pixels.data(), this->width, this->height, 0, 0);
}

// client!di.a (IZILjava/awt/Component;)V
void ImageProducerFrameBuffer::init(jint height, jint width, jvm::Ref<jext::java_awt_Component> component) {
    this->height = height;
    this->pixels = JArray<jint>(width * height + 1);
    this->width = width;
    this->setPixels();
    this->makeTarget();
}

// client!di.imageUpdate (Ljava/awt/Image;IIIII)Z
jboolean ImageProducerFrameBuffer::imageUpdate(jvm::Ref<jext::java_awt_Image> image, jint flags, jint x, jint y, jint width, jint height) {
    return true;
}

// client!di.requestTopDownLeftRightResend (Ljava/awt/image/ImageConsumer;)V
void ImageProducerFrameBuffer::requestTopDownLeftRightResend(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
}


} // namespace rt4
