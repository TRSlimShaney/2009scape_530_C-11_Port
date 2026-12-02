// rt4/FrameBuffer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FrameBuffer.h"

#include "rt4/BufferedImageFrameBuffer.h"
#include "rt4/ImageProducerFrameBuffer.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FrameBuffer -----------------------------------------------------------

FrameBuffer::FrameBuffer() {
}

FrameBuffer::~FrameBuffer() {
}

// client!kd.a (IIZLjava/awt/Component;)Lclient!vk;
jvm::Ref<FrameBuffer> FrameBuffer::create(jint width, jint height, jvm::Ref<jext::java_awt_Component> component) {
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

// client!vk.a (I)V
void FrameBuffer::makeTarget() {
    SoftwareRaster::setSize(this->pixels, this->width, this->height);
}


} // namespace rt4
