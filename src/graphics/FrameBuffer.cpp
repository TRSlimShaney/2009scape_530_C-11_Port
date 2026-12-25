#include "graphics/FrameBuffer.h"

#include "graphics/SoftwareRaster.h"

namespace rt4 {

Ref<FrameBuffer> FrameBuffer::create(int width, int height) {
    // One pixel more than the picture has, as in the original
    Ref<FrameBuffer> frameBuffer = makeRef<FrameBuffer>(Array<int>(width * height + 1), width, height);
    frameBuffer->makeTarget();
    return frameBuffer;
}

void FrameBuffer::makeTarget() {
    SoftwareRaster::setSize(pixels, width, height);
}

void FrameBuffer::draw(const Ref<jext::java_awt_Graphics>& graphics) {
    graphics->drawPixels(pixels.data(), width, height, 0, 0);
}

void FrameBuffer::drawPart(const Ref<jext::java_awt_Graphics>& graphics, int x, int y, int width, int height) {
    const Ref<jext::java_awt_Rectangle> clip = graphics->getClipBounds();
    graphics->clipRect(x, y, width, height);
    draw(graphics);
    if (clip == nullptr) {
        graphics->clearClip();
    } else {
        graphics->setClip(clip->x, clip->y, clip->width, clip->height);
    }
}

} // namespace rt4
