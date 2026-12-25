#ifndef RT4_FRAMEBUFFER_H
#define RT4_FRAMEBUFFER_H

#include "core/Array.h"
#include "core/Object.h"
#include "platform/jext.h"

namespace rt4 {

// The picture the software renderer draws, 0x00RRGGBB, and what puts it on the window
class FrameBuffer : public Object {
public:
    FrameBuffer(const Array<int>& pixels, int width, int height) : pixels(pixels), width(width), height(height) {}

    static Ref<FrameBuffer> create(int width, int height);  // a new one that is drawn to from now on

    void makeTarget();
    void draw(const Ref<jext::java_awt_Graphics>& graphics);
    void drawPart(const Ref<jext::java_awt_Graphics>& graphics, int x, int y, int width, int height);

    const Array<int> pixels;
    const int width, height;
};

} // namespace rt4

#endif
