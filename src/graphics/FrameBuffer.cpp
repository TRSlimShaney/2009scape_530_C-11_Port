#include "graphics/FrameBuffer.h"

#include "graphics/BufferedImageFrameBuffer.h"
#include "graphics/ImageProducerFrameBuffer.h"
#include "graphics/SoftwareRaster.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

FrameBuffer::FrameBuffer() {
}

FrameBuffer::~FrameBuffer() {
}

Ref<FrameBuffer> FrameBuffer::create(int width, int height, Ref<jext::java_awt_Component> component) {
    try {
        Ref<FrameBuffer> frameBuffer = makeRef<BufferedImageFrameBuffer>();
        frameBuffer->init(width, height, component);
        return frameBuffer;
    } catch (const jvm::Throwable&) {
        Ref<ImageProducerFrameBuffer> fallback = makeRef<ImageProducerFrameBuffer>();
        fallback->init(width, height, component);
        return fallback;
    }
}

void FrameBuffer::makeTarget() {
    SoftwareRaster::setSize(pixels, width, height);
}

} // namespace rt4
