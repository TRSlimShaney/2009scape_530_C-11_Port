#include "rt4/FrameBuffer.h"

#include "rt4/BufferedImageFrameBuffer.h"
#include "rt4/ImageProducerFrameBuffer.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

FrameBuffer::FrameBuffer() {
}

FrameBuffer::~FrameBuffer() {
}

jvm::Ref<FrameBuffer> FrameBuffer::create(int width, int height, jvm::Ref<jext::java_awt_Component> component) {
    try {
        jvm::Ref<FrameBuffer> frameBuffer = jvm::jnew<BufferedImageFrameBuffer>();
        frameBuffer->init(width, height, component);
        return frameBuffer;
    } catch (const jvm::Throwable&) {
        jvm::Ref<ImageProducerFrameBuffer> fallback = jvm::jnew<ImageProducerFrameBuffer>();
        fallback->init(width, height, component);
        return fallback;
    }
}

void FrameBuffer::makeTarget() {
    SoftwareRaster::setSize(pixels, width, height);
}

} // namespace rt4
