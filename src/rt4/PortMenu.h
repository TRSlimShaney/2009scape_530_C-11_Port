// Not in Java: the port's own settings menu, over the game. F10 opens and closes it, on any screen.
// Its layout and controls follow slim_platform's menu.c (MIT).
//
// It is drawn by the client itself (platform/Overlay.h), so unlike the graphics options it does not
// depend on the server's cache and can hold settings the original game has no place for. It also works when the client can't reach its
// server.
#ifndef RT4_PORTMENU_H
#define RT4_PORTMENU_H

#include "jvm/jvm.h"

namespace rt4 {

class PortMenu {
public:
    // Once a frame, on the game's thread: takes the menu's input and redraws it.
    static void frame();
    // After Preferences::read: uses the textures, SD picture, HUD scale, animation smoothing, frame limit and window size it found.
    static void applySaved();

    static constexpr jint UNLIMITED = 1000;  // Preferences::frameLimit for as many as it can draw

private:
    static void draw();
};

} // namespace rt4

#endif
