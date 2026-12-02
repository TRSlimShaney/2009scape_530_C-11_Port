// rt4/BufferedImageFrameBuffer.java -> C++11. Hand-ported.
#include "rt4/BufferedImageFrameBuffer.h"

#include "rt4/FrameBuffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BufferedImageFrameBuffer ----------------------------------------------

BufferedImageFrameBuffer::BufferedImageFrameBuffer() {
}

BufferedImageFrameBuffer::~BufferedImageFrameBuffer() {
}

// client!ti.a (IILjava/awt/Graphics;I)V
void BufferedImageFrameBuffer::draw(jvm::Ref<jext::java_awt_Graphics> graphics) {
    // Java: graphics.drawImage(this.image, 0, 0, this.component), the image being a view of pixels
    graphics->drawPixels(this->pixels.data(), this->width, this->height, 0, 0);
}

// client!ti.a (IZILjava/awt/Component;)V
void BufferedImageFrameBuffer::init(jint height, jint width, jvm::Ref<jext::java_awt_Component> component) {
    this->pixels = JArray<jint>(width * height + 1);
    this->height = height;
    this->width = width;
    // Java wraps pixels in a DirectColorModel(32, 0xFF0000, 0xFF00, 0xFF) BufferedImage; the port draws
    // the pixel array itself (platform/jext.h Graphics::drawPixels, same 0x00RRGGBB layout).
    this->component = component;
    this->makeTarget();
}

// client!ti.a (IIIILjava/awt/Graphics;I)V
void BufferedImageFrameBuffer::drawAt(jint width, jint x, jint height, jvm::Ref<jext::java_awt_Graphics> graphics, jint y) {
    Ref<jext::java_awt_Rectangle> clip = graphics->getClipBounds();
    graphics->clipRect(x, y, width, height);
    graphics->drawPixels(this->pixels.data(), this->width, this->height, 0, 0);
    if (clip == nullptr) {
        graphics->clearClip();
    } else {
        graphics->setClip(clip->x, clip->y, clip->width, clip->height);
    }
}


} // namespace rt4
