#include "rt4/FrameBuffer.h"

#include "rt4/BufferedImageFrameBuffer.h"
#include "rt4/ImageProducerFrameBuffer.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

FrameBuffer::FrameBuffer() {
}

FrameBuffer::~FrameBuffer() {
}

Ref<FrameBuffer> FrameBuffer::create(int width, int height, Ref<jext::java_awt_Component> component) {
    try {
        Ref<FrameBuffer> frameBuffer = jnew<BufferedImageFrameBuffer>();
        frameBuffer->init(width, height, component);
        return frameBuffer;
    } catch (const jvm::Throwable&) {
        Ref<ImageProducerFrameBuffer> fallback = jnew<ImageProducerFrameBuffer>();
        fallback->init(width, height, component);
        return fallback;
    }
}

void FrameBuffer::makeTarget() {
    SoftwareRaster::setSize(pixels, width, height);
}

} // namespace rt4
