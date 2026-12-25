#include "rt4/ImageProducerFrameBuffer.h"

#include "rt4/FrameBuffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// FrameBuffer.create's fallback when BufferedImageFrameBuffer fails. In Java this object feeds its
// pixels to an AWT image through the ImageProducer interface, pushing them again before each draw.
// The port has no AWT image: Graphics::drawPixels draws the pixel array itself, so there is
// nothing to push, and drawing gives the same picture.

ImageProducerFrameBuffer::ImageProducerFrameBuffer() {
}

ImageProducerFrameBuffer::~ImageProducerFrameBuffer() {
}

void ImageProducerFrameBuffer::addConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    imageConsumer = consumer;
    // Java then tells the consumer the image's size, colour model and hints
}

void ImageProducerFrameBuffer::flushPixels(int width, int height, int x, int y) {
    JSYNCHRONIZED(monitor);
    // Java: imageConsumer.setPixels(the rectangle), imageComplete(SINGLEFRAMEDONE)
}

void ImageProducerFrameBuffer::removeConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    if (imageConsumer == consumer) {
        imageConsumer = nullptr;
    }
}

void ImageProducerFrameBuffer::drawAt(int width, int x, int height, jvm::Ref<jext::java_awt_Graphics> graphics, int y) {
    flushPixels(width, height, x, y);
    Ref<jext::java_awt_Rectangle> clip = graphics->getClipBounds();
    graphics->clipRect(x, y, width, height);
    graphics->drawPixels(pixels.data(), this->width, this->height, 0, 0);
    if (clip == nullptr) {
        graphics->clearClip();
    } else {
        graphics->setClip(clip->x, clip->y, clip->width, clip->height);
    }
}

void ImageProducerFrameBuffer::startProduction(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    addConsumer(consumer);
}

void ImageProducerFrameBuffer::setPixels() {
    JSYNCHRONIZED(monitor);
    // Java: imageConsumer.setPixels(everything), imageComplete(SINGLEFRAMEDONE)
}

bool ImageProducerFrameBuffer::isConsumer(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
    JSYNCHRONIZED(monitor);
    return imageConsumer == consumer;
}

void ImageProducerFrameBuffer::draw(jvm::Ref<jext::java_awt_Graphics> graphics) {
    setPixels();
    graphics->drawPixels(pixels.data(), width, height, 0, 0);
}

void ImageProducerFrameBuffer::init(int height, int width, jvm::Ref<jext::java_awt_Component> component) {
    this->height = height;
    pixels = JArray<int>(width * height + 1);
    this->width = width;
    setPixels();
    makeTarget();
}

bool ImageProducerFrameBuffer::imageUpdate(jvm::Ref<jext::java_awt_Image> image, int flags, int x, int y, int width, int height) {
    return true;
}

void ImageProducerFrameBuffer::requestTopDownLeftRightResend(jvm::Ref<jext::java_awt_image_ImageConsumer> consumer) {
}

} // namespace rt4
