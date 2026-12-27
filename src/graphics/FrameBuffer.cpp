#include "graphics/FrameBuffer.h"

#include "client/Client.h"
#include "client/GameShell.h"
#include "graphics/SoftwareRaster.h"
#include "platform/Window.h"

namespace rt4 {

Owned<FrameBuffer> FrameBuffer::create(Client& client, int width, int height) {
    // One pixel more than the picture has, as in the original
    Owned<FrameBuffer> frameBuffer = makeOwned<FrameBuffer>(client, Array<int>(width * height + 1), width, height);
    frameBuffer->makeTarget();
    return frameBuffer;
}

void FrameBuffer::makeTarget() {
    client_.raster.setSize(pixels, width, height);
}

void FrameBuffer::show() const { show(0, 0, width, height); }

void FrameBuffer::show(int x, int y, int partWidth, int partHeight) const {
    platform::Window* const window = client_.window();
    if (window != nullptr) window->drawOnCanvas(pixels.data(), width, height, {x, y, partWidth, partHeight});
}

} // namespace rt4
