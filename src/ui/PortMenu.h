#ifndef RT4_PORTMENU_H
#define RT4_PORTMENU_H

#include <memory>

namespace rt4 {

class Client;

// Not in the original: the port's own settings menu, over the game. F10 opens and closes it, on any screen.
// Its layout and controls follow slim_platform's menu.c (MIT).
//
// It is drawn by the client itself (platform/Overlay.h), so unlike the graphics options it does not
// depend on the server's cache and can hold settings the original game has no place for. It also works
// when the client can't reach its server.
class PortMenu {
    Client& client_;

public:
    explicit PortMenu(Client& client);
    ~PortMenu();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PortMenu.cpp knows

    static constexpr int UNLIMITED = 1000;  // Preferences::frameLimit for as many as it can draw

    // Once a frame, on the game's thread: takes the menu's input and redraws it.
    void frame();
    // After Preferences::read: uses the textures, SD picture, animation smoothing, frame limit and window size it found.
    void applySaved();
};

} // namespace rt4

#endif
