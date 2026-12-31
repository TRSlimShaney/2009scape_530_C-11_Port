// Not in the original: what PadControls draws over the game, with the game's own fonts and in either renderer.
// Coordinates are the canvas's.
#ifndef RT4_PADDRAW_H
#define RT4_PADDRAW_H

#include <string>
#include "core/Text.h"
#include "platform/Gamepad.h"

namespace rt4 {

class Client;

class PadDraw {
public:
    static constexpr int HEIGHT = 17;  // of a button and its text

    static void fill(Client& client, int x, int y, int width, int height, int colour, int alpha);
    static void frame(Client& client, int x, int y, int width, int height, int colour);
    static void line(Client& client, int x1, int y1, int x2, int y2, int colour);
    static void text(Client& client, const Text& s, int x, int y, int colour, bool shadow = true);  // y: the top
    static Text string(const std::string& s);
    // Outside the viewport: SD draws only what changed, so there again next time, without this if it is gone.
    static void changed(Client& client, int x, int y, int width, int height);
    static int textWidth(Client& client, const Text& s);
    // A button by its name, or a PlayStation's by its shape. Returns its width.
    static int button(Client& client, platform::Gamepad::Button button, int x, int y);
    static int buttonWidth(Client& client, platform::Gamepad::Button button);
};

} // namespace rt4

#endif
