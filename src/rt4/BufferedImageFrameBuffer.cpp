#include "rt4/BufferedImageFrameBuffer.h"

#include "rt4/FrameBuffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

BufferedImageFrameBuffer::BufferedImageFrameBuffer() {
}

BufferedImageFrameBuffer::~BufferedImageFrameBuffer() {
}

void BufferedImageFrameBuffer::draw(jvm::Ref<jext::java_awt_Graphics> graphics) {
    // Java: graphics.drawImage(this.image, 0, 0, this.component), the image being a view of pixels
    graphics->drawPixels(pixels.data(), width, height, 0, 0);
}

void BufferedImageFrameBuffer::init(int height, int width, jvm::Ref<jext::java_awt_Component> component) {
    pixels = JArray<int>(width * height + 1);
    this->height = height;
    this->width = width;
    // Java wraps pixels in a DirectColorModel(32, 0xFF0000, 0xFF00, 0xFF) BufferedImage; the port draws
    // the pixel array itself (platform/jext.h Graphics::drawPixels, same 0x00RRGGBB layout).
    this->component = component;
    makeTarget();
}

void BufferedImageFrameBuffer::drawAt(int width, int x, int height, jvm::Ref<jext::java_awt_Graphics> graphics, int y) {
    Ref<jext::java_awt_Rectangle> clip = graphics->getClipBounds();
    graphics->clipRect(x, y, width, height);
    graphics->drawPixels(pixels.data(), this->width, this->height, 0, 0);
    if (clip == nullptr) {
        graphics->clearClip();
    } else {
        graphics->setClip(clip->x, clip->y, clip->width, clip->height);
    }
}

} // namespace rt4
