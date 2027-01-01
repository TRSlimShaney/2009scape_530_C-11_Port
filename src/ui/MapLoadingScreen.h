// Not in the original: what a console shows while it waits. It can take seconds to load a map. First a small box, as most
// loads are short; if it takes longer, the last picture is darkened, with a bar on it that moves.
#ifndef RT4_MAPLOADINGSCREEN_H
#define RT4_MAPLOADINGSCREEN_H

#include <cstdint>

#include "core/Object.h"

namespace rt4 {

class Client;
class Font;
class Text;

class MapLoadingScreen {
    Client& client_;

public:
    explicit MapLoadingScreen(Client& client);
    ~MapLoadingScreen();

    bool isUsed() const;  // or the original's box in the corner is
    void begin();
    void draw();                  // the small box, unless the large one is there; shown with the next frame
    void progress(double part);   // from 0 to 1. Shows it at once, if it is time to
    void end();

    void drawStart(bool isEverything);  // the same bar before the title screen, which it replaces the original's with
    void endStart();

    // The player has asked to log out, which the server does at its next tick or refuses, saying why in the chat
    void clicked(int component);
    void drawLeaving();  // with the game

private:
    int64_t begun_ = 0, shownAt_ = 0;
    int percent_ = 0, shown_ = 0;
    bool isOpen_ = false;
    int64_t leftAt_ = 0;    // or 0
    int messagesThen_ = 0;  // in the chat
    Ref<Font> font_;  // while it is open
    bool isFontOfGl_ = false, wasLookedFor_ = false;

    int top() const;
    void drawBox(int y, int percent);
    void drawSmall(const Text& text);
};

} // namespace rt4

#endif
