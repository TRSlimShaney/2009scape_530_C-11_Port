#ifndef RT4_FRAMEBUFFER_H
#define RT4_FRAMEBUFFER_H

#include "core/Array.h"
#include "core/Owned.h"
#include "core/Object.h"

namespace rt4 {

class Client;

// The picture the software renderer draws, 0x00RRGGBB, and what puts it on the window
class FrameBuffer {
    Client& client_;

public:
    FrameBuffer(Client& client, const Array<int>& pixels, int width, int height) : client_(client), pixels(pixels), width(width), height(height) {}

    static Owned<FrameBuffer> create(Client& client, int width, int height);  // a new one that is drawn to from now on

    void makeTarget();
    void show() const;  // on the canvas
    void show(int x, int y, int width, int height) const;  // a part of it

    const Array<int> pixels;
    const int width, height;
};

} // namespace rt4

#endif
