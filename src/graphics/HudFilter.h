// Not in the original: while one exists, HD's sprites and text are drawn with platform/SharpTexture.h if the
// HUD is enlarged (GameShell::fitCanvas). At its own size the drawing is the original's.
#ifndef RT4_HUDFILTER_H
#define RT4_HUDFILTER_H

#include "platform/SharpTexture.h"
#include "client/Client.h"
#include "client/GameShell.h"
#include "config/ConsoleProfile.h"

namespace rt4 {

class HudFilter {
    Client& client_;

public:
    typedef platform::SharpTexture Sharp;
    // The part of the texture drawn, in its pixels.
    HudFilter(Client& client, int left, int top, int width, int height, int flags)
        : client_(client), on_(client_.hudScaled() && !ConsoleProfile::isOn() && Sharp::begin(left, top, width, height, flags)) {}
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
