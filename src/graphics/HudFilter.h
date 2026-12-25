// Not in Java: while one exists, HD's sprites and text are drawn with platform/SharpTexture.h if the
// HUD is enlarged (GameShell::fitCanvas). At its own size the drawing is Java's.
#ifndef RT4_HUDFILTER_H
#define RT4_HUDFILTER_H

#include "platform/SharpTexture.h"
#include "client/GameShell.h"
#include "graphics/GlRenderer.h"

namespace rt4 {

class HudFilter {
public:
    typedef platform::SharpTexture Sharp;
    // The part of the texture drawn, in its pixels.
    HudFilter(int left, int top, int width, int height, int flags)
        : on_(GameShell::hudScaled() && Sharp::begin(GlRenderer::gl, left, top, width, height, flags)) {}
    ~HudFilter() {
        if (on_) Sharp::end();
    }

private:
    HudFilter(const HudFilter&);
    HudFilter& operator=(const HudFilter&);
    bool on_;
};

} // namespace rt4

#endif
